#include <SFML/Graphics.hpp>
#include <algorithm>
#include <format>
#include <random>
#include <vector>
// Exercise 5: Aiming, Angles & Projectiles (Turret Range)
//
// The Brakes:
//   - Stationary turret in the center of the window, 1 moving target type,
//     enemies don't shoot back.
//   - Flat structs + std::vector (Bullet, Target, Turret, GameState).
//
// Warm-Up:
//   - Draw a turret in the center of an 800x600 window (e.g. a circular base
//     + a rectangular barrel) that rotates to face the mouse cursor.
//   - Get mouse position relative to the window:
//       const auto mouse_pos = sf::Vector2f(sf::Mouse::getPosition(window));
//   - Compute aim vector: aim = mouse_pos - turret.position.
//   - Rotate barrel using SFML 3's sf::Angle:
//       barrel.setRotation(aim.angle());  // guard aim.lengthSquared() > 0.f!
//     (Note: sf::Vector2f::angle() returns an sf::Angle directly, with 0 deg
//      pointing along +X!)
//
// Core:
//   - Left-click (real-time
//   sf::Mouse::isButtonPressed(sf::Mouse::Button::Left))
//     spawns bullets traveling along the normalized aim vector, gated by a
//     fire-rate cooldown timer (e.g. 0.15s).
//   - Spawn drifting circular targets (e.g. from screen edges or random spots
//     with random drift velocity) into a std::vector.
//   - Check circle-vs-circle overlap between bullets and targets using
//     lengthSquared() (no sqrt needed!):
//       (a.pos - b.pos).lengthSquared() <= (a.r + b.r) * (a.r + b.r)
//     Destroy both bullet and target on hit, increment score, and sweep dead
//     entities with std::erase_if.
//
// Optional Stretch:
//   - Right-click fires a 3-bullet spread shot (e.g. -15 deg, 0 deg, +15 deg
//     using aim_dir.rotatedBy(sf::degrees(15.f))) on its own or shared
//     cooldown.
//   - Automatically clean up bullets (and targets) that leave the window
//   bounds.
constexpr float kTurretRadius = 32.f;
constexpr float kTurretCooldown = 0.15f;
constexpr sf::Vector2f kTurretBarrelSize = {32.f, 16.f};

constexpr float kTargetRadius = 16.f;
constexpr float kTargetSpeed = 220.f;
constexpr float kMaxSpawnTime = 1.0f;

constexpr float kBulletRadius = 4.f;
constexpr float kBulletSpeed = 450.f;

struct Target {
  float direction_x = 0.f;
  sf::Vector2f position{0.f, 0.f};
  bool alive = true;
  bool visible = false;
};

struct Bullet {
  sf::Vector2f direction;
  sf::Vector2f velocity;
  sf::Vector2f position;
  bool alive = true;
};

struct Turret {
  float current_cooldown_time = 0.f;
  bool shot_requested = false;
  bool is_spread_shot = false;
  sf::Vector2f position{0, 0};
  sf::Angle angle;
  sf::Vector2f aim_dir{1.f, 0.f};
  std::vector<Bullet> bullets;
};

struct GameState {
  unsigned int score = 0;
  float current_target_spawn_time = kMaxSpawnTime;
  sf::Vector2f field_size{800, 600};
  Turret turret{.position = {(field_size.x * 0.5f), (field_size.y * 0.5f)}};
  std::vector<Target> targets;
};

// function prototypes
void HandleInputs(GameState &s, sf::RenderWindow &w, float &a);
void HandleRealtimeInputs(GameState &s, sf::RenderWindow &w);
void Update(GameState &s, float dt);
void HandleCollisions(GameState &s);
void Render(const GameState &s, const sf::Font &font, sf::RenderTarget &t);

int main() {
  GameState state;
  sf::RenderWindow window(
      sf::VideoMode({static_cast<unsigned int>(state.field_size.x),
                     static_cast<unsigned int>(state.field_size.y)}),
      "EX05: Turret Range");
  window.setVerticalSyncEnabled(true);
  window.setKeyRepeatEnabled(false);

  const float fixed_dt = 1.f / 60.f;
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
      switch (ke->code) {
      case sf::Keyboard::Key::Escape:
        w.close();
        break;
      case sf::Keyboard::Key::R:
        s = GameState{};
        a = 0.f;
        break;
      default:
        break;
      }
    }
  }
}

void HandleRealtimeInputs(GameState &s, sf::RenderWindow &w) {
  if (!w.hasFocus()) {
    return;
  }
  const auto mouse_pos = sf::Vector2f(sf::Mouse::getPosition(w));
  auto aim = mouse_pos - s.turret.position;

  if (aim.lengthSquared() > 0.f) {
    s.turret.angle = aim.angle();
    s.turret.aim_dir = aim.normalized();
  }

  if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
    s.turret.shot_requested = true;
  }
  if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)) {
    s.turret.shot_requested = true;
    s.turret.is_spread_shot = true;
  }
}

bool BulletIsDead(const Bullet &b) { return !b.alive; }
bool TargetIsDead(const Target &t) { return !t.alive; }

void Update(GameState &s, float dt) {
  const auto target_diameter = kTargetRadius * 2;
  static std::mt19937 rng{std::random_device{}()};
  static std::uniform_real_distribution<float> dist_y(
      target_diameter, s.field_size.y - target_diameter);
  static std::uniform_real_distribution<float> dist_start_side(0, 1);

  s.turret.current_cooldown_time =
      std::max(0.f, s.turret.current_cooldown_time - dt);

  s.current_target_spawn_time = std::max(0.f, s.current_target_spawn_time - dt);

  if (s.current_target_spawn_time <= 0.f) {
    const auto should_spawn_left = dist_start_side(rng) < 0.5f;
    s.targets.push_back(Target{
        .direction_x = should_spawn_left ? 1.f : -1.f,
        .position = {should_spawn_left ? -target_diameter
                                       : s.field_size.x + target_diameter,
                     dist_y(rng)}});
    s.current_target_spawn_time = kMaxSpawnTime;
  }

  if (s.turret.shot_requested && s.turret.current_cooldown_time <= 0.f) {
    const auto muzzle_pos =
        s.turret.position +
        s.turret.aim_dir * (kTurretRadius + kTurretBarrelSize.x);
    s.turret.bullets.push_back(
        Bullet{.direction = s.turret.aim_dir,
               .velocity = s.turret.aim_dir * kBulletSpeed,
               .position = (muzzle_pos)});
    if (s.turret.is_spread_shot) {
      auto s1_aim = s.turret.aim_dir.rotatedBy(sf::degrees(-30));
      s.turret.bullets.push_back(Bullet{.direction = s1_aim,
                                        .velocity = s1_aim * kBulletSpeed,
                                        .position = (muzzle_pos)});

      auto s2_aim = s.turret.aim_dir.rotatedBy(sf::degrees(30));
      s.turret.bullets.push_back(Bullet{.direction = s2_aim,
                                        .velocity = s2_aim * kBulletSpeed,
                                        .position = (muzzle_pos)});
    }
    s.turret.current_cooldown_time =
        s.turret.is_spread_shot ? kTurretCooldown * 4.f : kTurretCooldown;
  }

  for (auto &b : s.turret.bullets) {
    b.position += b.velocity * dt;
  }

  for (auto &t : s.targets) {
    t.position.x += t.direction_x * kTargetSpeed * dt;
  }

  s.turret.shot_requested = false;
  s.turret.is_spread_shot = false;
}

void HandleCollisions(GameState &s) {

  for (auto &b : s.turret.bullets) {
    if (b.position.x <= 0 || b.position.y <= 0 ||
        b.position.x >= s.field_size.x || b.position.y > s.field_size.y) {
      b.alive = false;
    }
  }

  for (auto &t : s.targets) {
    // the target has to be "visible" before it can hit bounds. Turn the
    // visibility on when it enters screen. Just need to check x since the y is
    // fixed
    if (!t.visible && t.position.x > 0 && t.position.x < s.field_size.x) {
      t.visible = true;
    } else if (t.visible &&
               (t.position.x <= 0 || t.position.x >= s.field_size.x)) {
      t.alive = false;
    }
  }

  constexpr float hit_r = kBulletRadius + kTargetRadius;
  // check if bullet is hitting a target
  for (auto &b : s.turret.bullets) {
    if (!b.alive) {
      continue;
    }
    for (auto &t : s.targets) {
      if (!t.alive) {
        continue;
      }
      if ((b.position - t.position).lengthSquared() <= (hit_r * hit_r)) {
        b.alive = false;
        t.alive = false;
        s.score += 1;
        break;
      }
    }
  }

  std::erase_if(s.turret.bullets, BulletIsDead);
  std::erase_if(s.targets, TargetIsDead);
}

void Render(const GameState &s, const sf::Font &font, sf::RenderTarget &t) {

  static sf::CircleShape turret_body;
  static sf::RectangleShape turret_barrel;
  static sf::CircleShape bullet;
  static sf::CircleShape target;

  bullet.setRadius(kBulletRadius);
  bullet.setFillColor(sf::Color::Yellow);
  auto bullet_size = bullet.getLocalBounds().size;
  bullet.setOrigin(bullet_size * 0.5f);

  target.setRadius(kTargetRadius);
  target.setFillColor(sf::Color::Red);
  auto target_size = target.getLocalBounds().size;
  target.setOrigin(target_size * 0.5f);

  turret_body.setFillColor(sf::Color::Blue);
  turret_body.setRadius(kTurretRadius);
  auto bounds = turret_body.getLocalBounds();
  turret_body.setOrigin(bounds.size * 0.5f);
  turret_body.setPosition(s.turret.position);
  t.draw(turret_body);

  turret_barrel.setSize(kTurretBarrelSize);
  turret_barrel.setFillColor(sf::Color::Blue);
  turret_barrel.setOrigin({-kTurretRadius, kTurretBarrelSize.y * 0.5f});
  turret_barrel.setPosition({turret_body.getPosition()});
  turret_barrel.setRotation(s.turret.angle);
  t.draw(turret_barrel);

  for (const auto &b : s.turret.bullets) {
    bullet.setPosition(b.position);
    t.draw(bullet);
  }

  for (const auto &tgt : s.targets) {
    target.setPosition(tgt.position);
    t.draw(target);
  }

  sf::Text score(font);
  score.setCharacterSize(24);
  score.setFillColor(sf::Color::White);
  score.setString(std::format("SCORE: {:05}", s.score));
  score.setPosition({10, 10});
  t.draw(score);
}
