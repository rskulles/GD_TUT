#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <format>
#include <random>
#include <string>
// Exercise 6: Bullet Dodger & Object Pooling
//
// The Brakes:
//   - Pure dodging: no shooting back, no health bar (1 hit resets), max 2
//     bullet patterns (straight + player-aimed).
//   - Flat structs + fixed-size pool (or std::vector first, then upgrade to
//     std::array<Bullet, 500> for Stretch).
//
// Warm-Up:
//   - Movable player square in an 800x600 arena (WASD/arrows, normalized,
//     clamped inside bounds).
//   - Spawn straight bullets and player-aimed bullets from the screen edges.
//   - Track survival time (and best time); reset cleanly on any bullet hit.
//
// Core:
//   - Forgiving hitbox: give the player a smaller collision circle INSIDE
//     their visual square (e.g., 28x28 visual square with a radius-7 circle
//     centered inside it) so near-misses feel fair!
//   - Toggle key H: draw debug hitboxes (e.g. hollow outline circles over the
//     player's forgiving hitbox and each active bullet's collision circle).
//   - Script 3 escalating timed waves over 30 seconds (e.g., Wave 1: 0-10s
//     gentle straight streams; Wave 2: 10-20s faster + aimed shots; Wave 3:
//     20-30s+ dense multi-edge + aimed barrage) and show current wave + time.
//
// Optional Stretch:
//   - Replace dynamic std::vector push/erase with a fixed-size object pool:
//       std::array<Bullet, 500> bullets{};
//     with a `bool active = false;` flag.
//   - Spawning scans for (or tracks a cursor to) an inactive slot and
//     overwrites it; despawning just sets `b.active = false` (zero heap
//     allocations during gameplay, instant reset!).
//
//
struct Bullet {
  sf::Vector2f direction{0, 0};
  sf::Vector2f velocity{0, 0};
  sf::Vector2f position{0, 0};
  float radius = 8.f;
  bool is_alive = false;
  bool is_visible = false;
  bool is_aimed_at_player = false;
};

struct Player {
  sf::Vector2f direction{0.f, 0.f};
  sf::Vector2f velocity{0.f, 0.f};
  sf::Vector2f position{0.f, 0.f};
  sf::Vector2f size = {24.f, 24.f};
  float speed = 320.f;
  float hit_radius = 10.f;
  bool is_alive = true;
};

enum class State { Playing, RoundOver };

struct GameState {
  sf::Vector2f field_size{800, 600};
  Player player{.position = field_size * 0.5f};
  std::array<Bullet, 500> bullets{};
  float survival_time = 0.f;
  float best_time = 0.f;
  State current_state = State::Playing;
  bool show_debug = false;
  float base_spawn_time = 1.f;
  float remaining_spawn_time = base_spawn_time;
  unsigned int round = 1;
  unsigned int max_round = 3;
  float round_length = 10.f;
  float remaining_round_time = round_length;
  float base_bullet_speed = 200.f;
  float base_aim_at_player_percentage = 0.5f;
};

// function prototypes
void HandleInputs(GameState &s, sf::RenderWindow &w, float &a);
void HandleRealtimeInputs(GameState &s, sf::RenderWindow &w);
void Update(GameState &s, float dt);
void HandleCollisions(GameState &s);
void Render(const GameState &s, const sf::Font &f, sf::RenderTarget &t);

int main() {
  GameState state;
  sf::RenderWindow window(
      sf::VideoMode({static_cast<unsigned int>(state.field_size.x),
                     static_cast<unsigned int>(state.field_size.y)}),
      "EX06: Bullet Dodger", sf::Style::Default, sf::State::Windowed,
      sf::ContextSettings{.antiAliasingLevel = 8});
  window.setVerticalSyncEnabled(true);
  window.setFramerateLimit(0);
  window.setKeyRepeatEnabled(false);

  const float fixed_dt = 1.f / 300.f;
  float accumulator = 0.f;
  sf::Clock clock;
  const sf::Font font("/System/Library/Fonts/Menlo.ttc");
  while (window.isOpen()) {
    HandleInputs(state, window, accumulator);
    HandleRealtimeInputs(state, window);
    accumulator += std::min(clock.restart().asSeconds(), 0.25f);
    while (accumulator >= fixed_dt) {
      Update(state, fixed_dt);
      HandleCollisions(state);
      accumulator -= fixed_dt;
    }
    window.clear();
    Render(state, font, window);
    window.display();
  }
  return 0;
}

void HandleInputs(GameState &s, sf::RenderWindow &w, float &a) {
  while (auto e = w.pollEvent()) {
    if (e->is<sf::Event::Closed>()) {
      w.close();
    } else if (const auto *ke = e->getIf<sf::Event::KeyPressed>()) {
      switch (ke->code) {
      case sf::Keyboard::Key::Escape:
        w.close();
        break;
      case sf::Keyboard::Key::R:
        s = GameState{.best_time = s.best_time, .show_debug = s.show_debug};
        a = 0.f;
        break;
      case sf::Keyboard::Key::H:
        s.show_debug = !s.show_debug;
        break;
      default:
        break;
      }
    }
  }
}

void HandleRealtimeInputs(GameState &s, sf::RenderWindow &w) {
  (void)w;

  if (s.current_state != State::Playing) {
    return;
  }

  s.player.direction = {0.f, 0.f};

  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
    s.player.direction.x -= 1;
  }

  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
    s.player.direction.x += 1;
  }

  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
    s.player.direction.y -= 1;
  }

  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
    s.player.direction.y += 1;
  }

  if (s.player.direction.lengthSquared() > 0.f) {
    s.player.direction = s.player.direction.normalized();
  }
}

bool BulletIsDead(const Bullet &b) { return !b.is_alive; }

void Update(GameState &s, float dt) {
  static std::mt19937 rng{std::random_device{}()};
  static std::uniform_real_distribution<float> dist_standard(0, 1);
  // 0 top 1 right 2 bottom 3 left
  static std::uniform_int_distribution<unsigned int> dist_where(0, 3);
  if (s.current_state != State::Playing) {
    return;
  }

  // keep track of survival time
  s.survival_time += dt;
  if (s.survival_time > s.best_time) {
    s.best_time = s.survival_time;
  }

  // keep track of the round
  s.remaining_round_time = std::max(0.f, s.remaining_round_time - dt);
  if (s.remaining_round_time <= 0 && s.round < s.max_round) {
    s.round += 1;
    s.remaining_round_time = s.round_length;
    if (s.round > 1) {
      s.base_spawn_time = 0.5;
    }
    if (s.round > 2) {
      s.base_spawn_time = 0.2f;
      s.base_bullet_speed = s.base_bullet_speed * 2.f;
      s.base_aim_at_player_percentage = 0.75f;
    }
  }

  // spawn in a bullet
  s.remaining_spawn_time = std::max(0.f, s.remaining_spawn_time - dt);
  if (s.remaining_spawn_time <= 0.f) {

    auto should_attack_player = false;
    if (s.round > 1) {
      should_attack_player =
          dist_standard(rng) < s.base_aim_at_player_percentage;
    }
    auto *b = std::find_if(s.bullets.begin(), s.bullets.end(), BulletIsDead);
    if (b != s.bullets.end()) {
      const auto edge = dist_where(rng);
      sf::Vector2f pos = {0.f, 0.f};
      switch (edge) {
      case 0:
        pos.y = -b->radius;
        pos.x = dist_standard(rng) * s.field_size.x;
        b->direction = {0.f, 1.f};
        break;
      case 1:
        pos.y = dist_standard(rng) * s.field_size.y;
        pos.x = s.field_size.x + b->radius;
        b->direction = {-1.f, 0.f};
        break;
      case 2:
        pos.y = s.field_size.y + b->radius;
        pos.x = dist_standard(rng) * s.field_size.x;
        b->direction = {0.f, -1.f};
        break;
      case 3:
        pos.y = dist_standard(rng) * s.field_size.y;
        pos.x = -b->radius;
        b->direction = {1.f, 0.f};
        break;
      }
      b->is_alive = true;
      b->is_visible = false;

      b->position = pos;

      if (should_attack_player) {
        b->direction = (s.player.position - b->position).normalized();
      }

      b->is_aimed_at_player = should_attack_player;
      b->velocity = b->direction * s.base_bullet_speed;
    }
    s.remaining_spawn_time = s.base_spawn_time;
  }

  for (auto &b : s.bullets) {
    if (!b.is_alive) {
      continue;
    }
    b.position += b.velocity * dt;
  }

  s.player.velocity = s.player.direction * s.player.speed;
  s.player.position += s.player.velocity * dt;
}

void HandleCollisions(GameState &s) {

  // make bullets in the playfield "visible" to collisions from the arena
  for (auto &b : s.bullets) {
    if (!b.is_alive || b.is_visible) {
      continue;
    }
    if (b.position.x > 0 && b.position.x < s.field_size.x && b.position.y > 0 &&
        b.position.y < s.field_size.y) {
      b.is_visible = true;
    }
  }

  // Keep player in bounds
  if (s.player.position.x - (s.player.size.x * 0.5) < 0) {
    s.player.position.x = s.player.size.x * 0.5;
    s.player.velocity.x = 0;
  }

  if (s.player.position.x + (s.player.size.x * 0.5) > s.field_size.x) {
    s.player.position.x = s.field_size.x - (s.player.size.x * 0.5);
    s.player.velocity.x = 0;
  }

  if (s.player.position.y - (s.player.size.y * 0.5) < 0) {
    s.player.position.y = s.player.size.y * 0.5;
    s.player.velocity.y = 0;
  }

  if (s.player.position.y + (s.player.size.y * 0.5) > s.field_size.y) {
    s.player.position.y = s.field_size.y - (s.player.size.y * 0.5);
    s.player.velocity.y = 0;
  }

  // kill bullets outside bounds that are visible and switch to round over if it
  // is colliding with the player
  auto r = s.player.hit_radius + Bullet{}.radius;
  for (auto &b : s.bullets) {
    if (!b.is_alive || !b.is_visible) {
      continue;
    }
    if ((b.position - s.player.position).lengthSquared() < r * r) {
      s.current_state = State::RoundOver;
      return;
    }
    if ((b.position.x + b.radius) < 0 ||
        b.position.x - b.radius > s.field_size.x ||
        (b.position.y + b.radius) < 0 ||
        b.position.y - b.radius > s.field_size.y) {
      b.is_alive = false;
      b.is_visible = false;
    }
  }
}

std::string Vector2fToString(std::string tag, const sf::Vector2f &v) {
  return std::format("{}: {:.3f}, {:.3f}", tag, v.x, v.y);
}

void Render(const GameState &s, const sf::Font &f, sf::RenderTarget &t) {
  static sf::RectangleShape player;
  player.setFillColor(sf::Color::Blue);
  player.setSize(s.player.size);
  player.setOrigin(player.getLocalBounds().getCenter());
  player.setPosition(s.player.position);
  t.draw(player);

  sf::Text score_text(f);
  score_text.setFillColor(sf::Color::White);
  score_text.setCharacterSize(18);
  score_text.setString(std::format("Time: {:06.2f}s\nBest: {:06.2f}s ",
                                   s.survival_time, s.best_time));
  score_text.setPosition({10, 10.f});
  t.draw(score_text);

  sf::Text round_text(f);
  round_text.setFillColor(sf::Color::White);
  round_text.setCharacterSize(18);
  if (s.round < 3) {
    round_text.setString(std::format("Round: {:03} Next Round In: {:05.2f}s",
                                     s.round, s.remaining_round_time));
  } else {
    round_text.setString(std::format("Final Round", s.round));
  }

  round_text.setPosition(
      {s.field_size.x - round_text.getLocalBounds().size.x - 10.f,
       s.field_size.y - 10.f - round_text.getLocalBounds().size.y});
  t.draw(round_text);

  static sf::CircleShape bullet;

  for (const auto &b : s.bullets) {
    if (!b.is_alive) {
      continue;
    }
    bullet.setFillColor(b.is_aimed_at_player ? sf::Color::Red
                                             : sf::Color::Yellow);
    bullet.setRadius(b.radius);
    bullet.setOrigin(bullet.getGeometricCenter());
    bullet.setPosition(b.position);
    t.draw(bullet);
  }
  if (s.show_debug) {
    sf::Text debug_text(f);
    debug_text.setFillColor(sf::Color::Green);
    debug_text.setCharacterSize(14);
    debug_text.setString(
        std::format("player:\n\t{}\n\t{}\n\t{}",
                    Vector2fToString("velocity", s.player.velocity),
                    Vector2fToString("direction", s.player.direction),
                    Vector2fToString("position", s.player.position)));
    debug_text.setPosition(
        {s.field_size.x - 10.f - debug_text.getLocalBounds().size.x, 10.f});
    t.draw(debug_text);
    static sf::CircleShape debug_hitbox;
    debug_hitbox.setRadius(s.player.hit_radius);
    debug_hitbox.setPointCount(40);
    debug_hitbox.setFillColor(sf::Color::Magenta);
    debug_hitbox.setOrigin(debug_hitbox.getGeometricCenter());
    debug_hitbox.setPosition(s.player.position);
    t.draw(debug_hitbox);
  }
  if (s.current_state == State::RoundOver) {
    sf::Text game_over(f, "GAME OVER PRESS R TO RESTART");
    game_over.setCharacterSize(42);
    game_over.setOrigin(game_over.getLocalBounds().getCenter());
    game_over.setPosition(s.field_size * 0.5f);
    t.draw(game_over);
  }
}
