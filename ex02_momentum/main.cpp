#include <SFML/Graphics.hpp>
#include <algorithm>
#include <iostream>
// Exercise 2: Velocity, Acceleration & Friction
//
// The Brakes:
//   - Still one square in an empty room; use a plain Player struct.
//
// Warm-Up:
//   - Switch from directly modifying position to updating velocity and
//     integrating: position += velocity * dt.
//   - Sync the sf::RectangleShape position from player.position each frame,
//     and clamp inside the window bounds (zeroing velocity on a hit edge so
//     you don't "store" momentum into a wall).
//
// Core:
//   - Apply acceleration while movement keys are held (using normalized input
//     direction, with += / -= so opposing keys cancel cleanly).
//   - Clamp velocity magnitude to a max_speed (hint: guard lengthSquared()
//     before normalizing/scaling).
//   - Apply friction/deceleration when no input is held (or opposite to current
//     velocity) so movement feels weighty and comes to a clean stop without
//     drifting or oscillating (zero out velocity once speed <= friction * dt).
//
// Optional Stretch:
//   - Add a directional dash impulse on Space with a 1-second cooldown timer.

struct Player {
  bool dash_requested = false;
  sf::Vector2f position{0, 0};
  sf::Vector2f velocity{0, 0};
  sf::Vector2f direction{0, 0};
  sf::Vector2f size{16, 16};
  float dash_cooldown = 0.f;

  float max_speed = 100.f;
  float prev_speed = 0.f;
  float time_to_max_speed = 0.3f;
  float time_to_stop = 0.2f;
  float acceleration = max_speed / time_to_max_speed;
  float friction = max_speed / time_to_stop;
  float dash_speed = 400.f;
  float max_dash_cooldown = 1.f;
};

void CreatePlayerDrawable(Player &p, sf::RectangleShape &s);
void SetPlayerDirection(Player &p);
void ClampPlayerToRect(Player &p, const sf::FloatRect &rect);
void LogPlayer(Player &p);
int main() {
  Player player;
  sf::RectangleShape shape;
  sf::RenderWindow window(sf::VideoMode({800, 600}), "Ex01 Movement");
  window.setKeyRepeatEnabled(false);
  window.setVerticalSyncEnabled(false);
  window.setFramerateLimit(60);

  sf::RectangleShape outter_bar;
  outter_bar.setSize({100, 8});
  outter_bar.setPosition({10, 10});
  outter_bar.setOutlineThickness(1.0);
  outter_bar.setOutlineColor(sf::Color::White);
  outter_bar.setFillColor(sf::Color::Transparent);

  sf::RectangleShape inner_bar;
  inner_bar.setSize({100, 8});
  inner_bar.setFillColor(sf::Color::Green);
  inner_bar.setPosition({10, 10});

  sf::Clock clock;

  std::cout << "\033[2J";

  while (window.isOpen()) {

    auto dt = clock.restart().asSeconds();
    while (auto e = window.pollEvent()) {
      if (e->is<sf::Event::Closed>()) {
        window.close();
      } else if (auto k = e->getIf<sf::Event::KeyPressed>()) {
        switch (k->code) {
        case sf::Keyboard::Key::Escape:
          window.close();
          break;
        case sf::Keyboard::Key::Space:
          player.dash_requested = true;
          break;
        default:
          break;
        }
      }
    }

    player.dash_cooldown = std::max(0.f, player.dash_cooldown - dt);
    SetPlayerDirection(player);

    if (player.direction.lengthSquared() > 0.f) {
      player.velocity += player.direction * (player.acceleration * dt);
      const auto cap = std::max(player.prev_speed, player.max_speed);
      if (const auto speed = player.velocity.length(); speed > cap) {
        player.velocity *= (cap / speed);
      }
    } else if (player.prev_speed > 0.f) {
      const auto drop = player.friction * dt;
      player.velocity = (player.prev_speed <= drop)
                            ? sf::Vector2f({0, 0})
                            : player.velocity * ((player.prev_speed - drop) /
                                                 player.prev_speed);
    }

    if (const auto speed = player.velocity.length(); speed > player.max_speed) {
      const float new_speed =
          std::max(player.max_speed, speed - (2.f * player.friction * dt));
      player.velocity *= new_speed / speed;
    }

    if (player.dash_requested && player.dash_cooldown <= 0.f &&
        player.direction.lengthSquared() > 0.f) {
      player.velocity = player.dash_speed * player.direction;
      player.dash_cooldown = player.max_dash_cooldown;
    }

    player.position += player.velocity * dt;

    ClampPlayerToRect(player, sf::FloatRect(
                                  {
                                      0.f,
                                      0.f,
                                  },
                                  {800.f, 600.f}));

    inner_bar.setSize({100.f - (player.dash_cooldown * 100.f), 8});
    inner_bar.setFillColor(inner_bar.getSize().x < 100.f ? sf::Color::Red
                                                         : sf::Color::Green);
    player.dash_requested = false;
    player.prev_speed = player.velocity.length();

    LogPlayer(player);
    window.clear();
    CreatePlayerDrawable(player, shape);
    window.draw(shape);
    window.draw(outter_bar);
    window.draw(inner_bar);
    window.display();
  }
  return 0;
}

void CreatePlayerDrawable(Player &p, sf::RectangleShape &s) {
  s.setSize(p.size);
  s.setPosition(p.position);
  s.setFillColor(sf::Color::Blue);
}

void SetPlayerDirection(Player &p) {

  p.direction = {0, 0};

  // Up
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
    p.direction.y -= 1;
  }

  // Down
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
    p.direction.y += 1;
  }

  // Left
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
    p.direction.x -= 1;
  }

  // Right
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
    p.direction.x += 1;
  }

  // Normalize
  if (p.direction.lengthSquared() > 0) {
    p.direction = p.direction.normalized();
  }
}

void ClampPlayerToRect(Player &p, const sf::FloatRect &rect) {

  if (p.position.x < rect.position.x) {
    p.position.x = rect.position.x;
    p.velocity.x = 0;
  }

  if (p.position.y < rect.position.y) {
    p.position.y = rect.position.y;
    p.velocity.y = 0;
  }

  if ((p.position.x + p.size.x) > (rect.position.x + rect.size.x)) {
    p.position.x = (rect.position.x + rect.size.x) - p.size.x;
    p.velocity.x = 0;
  }

  if ((p.position.y + p.size.y) > (rect.position.y + rect.size.y)) {
    p.position.y = (rect.position.y + rect.size.y) - p.size.y;
    p.velocity.y = 0;
  }
}

void LogPlayer(Player &p) {
  std::cout << std::format("\033[H"
                           "dir:     ({:6.2f}, {:6.2f})\033[K\n"
                           "vel:     ({:6.1f}, {:6.1f})\033[K\n"
                           "pos:     ({:6.1f}, {:6.1f})\033[K\n"
                           "dash cd: {:.2f}s\033[K\n",
                           p.direction.x, p.direction.y, p.velocity.x,
                           p.velocity.y, p.position.x, p.position.y,
                           p.dash_cooldown)
            << std::flush;
}
