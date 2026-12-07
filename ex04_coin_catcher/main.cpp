#include <SFML/Graphics.hpp>
#include <algorithm>
#include <format>
#include <random>
#include <vector>
// Exercise 4: Dynamic Spawning & Safe Removal (Coin Catcher)
//
// The Brakes:
//   - Top-to-bottom falling objects only; no shooting or waves yet.
//   - Keep entities in flat structs + std::vector (e.g., std::vector<Item>).
//
// Warm-Up:
//   - Create a left/right movable player catcher near the bottom of an 800x600
//     window.
//   - Spawn falling squares (coins) at random X positions every ~1 second into
//     a std::vector, update their Y positions each tick, and draw them all.
//
// Core:
//   - Detect overlap between the player and falling coins (findIntersection)
//     to increment score and mark collected coins for removal.
//   - Safely remove BOTH collected and off-screen coins at the END of the
//     update step without iterator invalidation:
//       std::erase_if(state.coins, [](const Coin& c) { return !c.alive; });
//   - Add a 30-second countdown round timer; when time hits 0, freeze gameplay
//     (round over) and allow pressing R to cleanly reset everything (score,
//     timer, player, and clearing the vector).
//
// Optional Stretch:
//   - Also spawn red hazard squares (e.g., 25% chance) that subtract 3 seconds
//     from the round timer when touched.
//
constexpr float kFloorHeight = 100.f;
constexpr float kPlayerSize = 32.f;
constexpr float kObjectSize = 16.f;
constexpr float kMaxResetTime = 3.f;
constexpr float kMaxGameTime = 90.f;
constexpr float kMaxCoinDropTime = 1.f;
constexpr float kFallingObjectBaseSpeed = 200.f;
constexpr float kPlayerBaseSpeed = 320.f;
constexpr float kHazardPenaltyTime = 3.0f;

enum class FallingObjectType { Coin, Hazard, Count };

struct FallingObject {
  FallingObjectType type = FallingObjectType::Coin;
  bool alive = true;
  sf::Vector2f position{0, 0};
};

struct Player {
  float direction_x = 0.f;
  sf::Vector2f position{0, 0};
};

enum class SystemState { Countdown, Playing, RoundOver, Count };

struct GameState {
  float play_time_remaining = kMaxGameTime;
  float reset_time_remaining = kMaxResetTime;
  float coin_drop_time_remaining = kMaxCoinDropTime;
  unsigned int coins_collected = 0;
  unsigned int high_score = 0;
  SystemState current_state = SystemState::Countdown;
  sf::Vector2f field_size{800, 600};
  sf::FloatRect floor{{0, field_size.y - kFloorHeight},
                      {field_size.x, kFloorHeight}};
  Player player{.position = {(field_size.x - kPlayerSize) * 0.5f,
                             floor.position.y - kPlayerSize}};
  std::vector<FallingObject> falling_objects{};
  bool is_high_score = false;
};

// function prototypes
void HandleInputs(GameState &s, sf::RenderWindow &w, float &a);
void HandleRealtimeInputs(GameState &s);
void Update(GameState &s, float dt);
void HandleCollisions(GameState &s);
void Render(const GameState &s, const sf::Font &font, sf::RenderTarget &t);
sf::FloatRect GetCollisionShape(const Player &p);
sf::FloatRect GetCollisionShape(const FallingObject &o);

int main() {
  GameState state;
  sf::RenderWindow window(
      sf::VideoMode({static_cast<unsigned int>(state.field_size.x),
                     static_cast<unsigned int>(state.field_size.y)}),
      "EX04: Coin Catcher");
  window.setVerticalSyncEnabled(true);
  window.setKeyRepeatEnabled(false);

  const float fixed_dt = 1.f / 60.f;
  float accumulator = 0.f;
  sf::Clock clock;
  const sf::Font font("/System/Library/Fonts/Menlo.ttc");
  while (window.isOpen()) {
    HandleInputs(state, window, accumulator);
    HandleRealtimeInputs(state);
    accumulator += std::min(clock.restart().asSeconds(), 0.25f);
    while (accumulator >= fixed_dt) {
      Update(state, fixed_dt);
      HandleCollisions(state);
      accumulator -= fixed_dt;
    }
    window.clear(sf::Color::Cyan);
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
      const auto hs = s.high_score;
      switch (ke->code) {
      case sf::Keyboard::Key::Escape:
        w.close();
        break;
      case sf::Keyboard::Key::R:
        s = GameState{};
        s.high_score = hs;
        a = 0.f;
        break;
      default:
        break;
      }
    }
  }
}

void HandleRealtimeInputs(GameState &s) {
  if (s.current_state != SystemState::Playing) {
    return;
  }
  s.player.direction_x = 0;
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
    s.player.direction_x -= 1;
  }

  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
    s.player.direction_x += 1;
  }
}

void Update(GameState &s, float dt) {
  static std::mt19937 rng{std::random_device{}()};
  static std::uniform_real_distribution<float> dist_hazard(0, 1);
  static std::uniform_real_distribution<float> dist_placement(
      0, s.field_size.x - kObjectSize);

  if (s.current_state == SystemState::Countdown) {
    s.reset_time_remaining -= dt;
    if (s.reset_time_remaining <= 0.f) {
      s.current_state = SystemState::Playing;
    }
  } else if (s.current_state == SystemState::Playing) {
    // check play time and switch to round over if the round is over
    s.play_time_remaining -= dt;
    if (s.play_time_remaining <= 0) {
      s.current_state = SystemState::RoundOver;
      return;
    }

    // check if we need to spawn a falling object
    s.coin_drop_time_remaining -= dt;
    if (s.coin_drop_time_remaining <= 0) {
      auto type = dist_hazard(rng) < 0.25 ? FallingObjectType::Hazard
                                          : FallingObjectType::Coin;
      auto position = type == FallingObjectType::Hazard ? s.player.position.x
                                                        : dist_placement(rng);
      s.falling_objects.push_back(
          FallingObject{.type = type, .position{position, 0}});
      s.coin_drop_time_remaining = kMaxCoinDropTime;
    }

    // move the falling object
    for (auto &fo : s.falling_objects) {
      fo.position.y += kFallingObjectBaseSpeed *
                       (fo.type == FallingObjectType::Coin ? 1.f : 3.5f) * dt;
    }

    // move the player
    s.player.position.x += s.player.direction_x * kPlayerBaseSpeed * dt;
  } else if (s.current_state == SystemState::RoundOver) {
    if (s.coins_collected > s.high_score) {
      s.high_score = s.coins_collected;
      s.is_high_score = true;
    }
  }
}

void HandleCollisions(GameState &s) {
  // keep the player in bounds
  if (s.player.position.x < 0) {
    s.player.position.x = 0;
  }

  if (s.player.position.x + kPlayerSize > s.field_size.x) {
    s.player.position.x = s.field_size.x - kPlayerSize;
  }

  auto player_rect = GetCollisionShape(s.player);
  for (auto &o : s.falling_objects) {
    auto object_shape = GetCollisionShape(o);

    // check if the player is intersecting the object
    if (player_rect.findIntersection(object_shape)) {
      o.alive = false;
      switch (o.type) {
      case FallingObjectType::Coin:
        s.coins_collected += 1;
        break;
      case FallingObjectType::Hazard:
        s.play_time_remaining =
            std::max(0.f, s.play_time_remaining - kHazardPenaltyTime);
        break;
      default:
        break;
      }
    }
    // we don't need to check the floor if the object is already dead
    if (!o.alive) {
      continue;
    }

    // check if the floor is intersecting the object
    if (s.floor.findIntersection(object_shape)) {
      o.alive = false;
    }
  }
  // remove dead objects
  std::erase_if(s.falling_objects,
                [](const FallingObject &o) { return !o.alive; });
}

sf::FloatRect GetCollisionShape(const Player &p) {
  return sf::FloatRect{p.position, {kPlayerSize, kPlayerSize}};
}

sf::FloatRect GetCollisionShape(const FallingObject &o) {
  return sf::FloatRect{o.position, {kObjectSize, kObjectSize}};
}

void Render(const GameState &s, const sf::Font &font, sf::RenderTarget &t) {
  static sf::RectangleShape player_floor_hazard;
  static sf::CircleShape coin;
  coin.setFillColor(sf::Color::Yellow);
  coin.setRadius(kObjectSize * 0.5f);
  coin.setPointCount(12);

  // always draw the floor
  player_floor_hazard.setFillColor(sf::Color::Green);
  player_floor_hazard.setPosition(s.floor.position);
  player_floor_hazard.setSize(s.floor.size);
  t.draw(player_floor_hazard);

  // always draw the player
  player_floor_hazard.setFillColor(sf::Color::Blue);
  player_floor_hazard.setPosition(s.player.position);
  player_floor_hazard.setSize({kPlayerSize, kPlayerSize});
  t.draw(player_floor_hazard);
  // The only squares left to draw will be the hazards
  player_floor_hazard.setFillColor(sf::Color::Red);
  player_floor_hazard.setSize({kObjectSize, kObjectSize});

  if (s.current_state == SystemState::Countdown) {
    // render the countdown
    sf::Text cd_text(font);
    cd_text.setCharacterSize(56);
    cd_text.setFillColor(sf::Color::White);
    cd_text.setString(std::format("Ready in {:.0f}", s.reset_time_remaining));
    const auto bounds = cd_text.getLocalBounds();
    cd_text.setPosition({(s.field_size.x - bounds.size.x) * 0.5f,
                         (s.field_size.y - bounds.size.y) * 0.5f});
    t.draw(cd_text);
  } else if (s.current_state == SystemState::Playing) {
    // render the falling objects and score
    for (const auto &o : s.falling_objects) {
      if (o.type == FallingObjectType::Coin) {
        coin.setPosition(o.position);
        t.draw(coin);
      } else if (o.type == FallingObjectType::Hazard) {
        player_floor_hazard.setPosition(o.position);
        t.draw(player_floor_hazard);
      }
    }
    // render the score
    sf::Text score_time(font);
    score_time.setFillColor(sf::Color::White);
    score_time.setCharacterSize(24);
    score_time.setPosition({10.f, 10.f});
    score_time.setString(std::format("score: {:03}", s.coins_collected));
    t.draw(score_time);
    // render the remaining time
    score_time.setString(std::format("time: {:02.0f}", s.play_time_remaining));
    auto bounds = score_time.getLocalBounds();
    score_time.setPosition({s.field_size.x - bounds.size.x - 10, 10});
    t.draw(score_time);
  } else if (s.current_state == SystemState::RoundOver) {
    sf::Text round_over_text(font);
    round_over_text.setCharacterSize(24);
    if (s.is_high_score) {
      round_over_text.setString(std::format(
          "A NEW HIGH SCORE OF {}!\nPress 'R' to Restart", s.high_score));
      auto bounds = round_over_text.getLocalBounds();
      round_over_text.setPosition({(s.field_size.x - bounds.size.x) * 0.5f,
                                   (s.field_size.y - bounds.size.y) * 0.5f});
    } else {
      round_over_text.setString(
          std::format("Your Score {}, High Score {}\nPress 'R' to Restart",
                      s.coins_collected, s.high_score));
      auto bounds = round_over_text.getLocalBounds();
      round_over_text.setPosition({(s.field_size.x - bounds.size.x) * 0.5f,
                                   (s.field_size.y - bounds.size.y) * 0.5f});
    }
    t.draw(round_over_text);
  }
}
