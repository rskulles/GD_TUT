#include <SFML/Graphics.hpp>

// Exercise 1: Window, Delta Time & Clean Movement
//
// The Brakes:
//   - 1 .cpp file, 1 sf::RectangleShape, no velocity/acceleration yet, no
//     obstacles.
//
// Warm-Up:
//   - Open an 800x600 sf::RenderWindow, handle sf::Event::Closed (and Escape).
//   - Create a colored sf::RectangleShape and move it with WASD or arrow keys
//     using real-time input: sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W).
//
// Core:
//   - Track frame delta time with sf::Clock:
//       const float dt = clock.restart().asSeconds();
//     and scale movement by speed * dt.
//   - Normalize the input direction vector so diagonal movement matches
//     cardinal speed (guard zero length first: if (dir.lengthSquared() > 0.f)
//     dir = dir.normalized();).
//   - Clamp the square inside the window bounds (remembering the square's
//   size).
//
// Optional Stretch:
//   - Add a key to cycle framerate limits (30, 60, 0 = uncapped) and verify
//     that movement speed stays identical.

int main() {

  sf::RenderWindow window(sf::VideoMode({800, 600}), "Ex01 Movement");
  window.setKeyRepeatEnabled(false);
  window.setVerticalSyncEnabled(false);
  window.setFramerateLimit(60);

  sf::RectangleShape shape({64, 64});
  shape.setFillColor(sf::Color::Red);
  sf::Clock clock;
  auto speed = 100.f;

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

        default:
          break;
        }
      }
    }

    sf::Vector2f player_direction({0, 0});
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
      player_direction.y = -1;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
      player_direction.y = 1;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
      player_direction.x = -1;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
      player_direction.x = 1;
    }
    if (player_direction.lengthSquared() > 0) {
      player_direction = player_direction.normalized();
    }

    shape.move(player_direction * (dt * speed));
    auto s_pos = shape.getPosition();
    auto s_size = shape.getSize();
    if (s_pos.x < 0) {
      s_pos.x = 0;
    } else if ((s_pos.x + s_size.x) > window.getSize().x) {
      s_pos.x = window.getSize().x - s_size.x;
    }
    if (s_pos.y < 0) {
      s_pos.y = 0;
    } else if ((s_pos.y + s_size.y) > window.getSize().y) {
      s_pos.y = window.getSize().y - s_size.y;
    }
    shape.setPosition(s_pos);

    window.clear();
    window.draw(shape);
    window.display();
  }

  return 0;
}
