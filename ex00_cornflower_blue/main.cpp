#include <SFML/Graphics.hpp>

// Exercise 0: Hello, Cornflower Blue
//
// Warm-Up:
//   - Create an 800x600 sf::RenderWindow:
//       sf::RenderWindow window(sf::VideoMode({800, 600}), "Ex00: Cornflower
//       Blue");
//   - Run a while (window.isOpen()) loop.
//   - Poll events with:
//       while (const std::optional event = window.pollEvent()) { ... }
//   - Close the window on event->is<sf::Event::Closed>().
//   - Clear to Cornflower Blue: sf::Color(100, 149, 237), then
//   window.display().
//
// Core:
//   - Handle Escape to close the window via:
//       if (const auto* key = event->getIf<sf::Event::KeyPressed>()) { ... }
//   - Pick your frame pacing (e.g. window.setFramerateLimit(60) or VSync—never
//   both!).
//
// Optional Stretch:
//   - Press Space to toggle between Cornflower Blue and dark slate (30, 34,
//   42).

int main() {
  sf::RenderWindow window(sf::VideoMode(sf::Vector2u(800, 600)),
                          "Ex00: Cornflower Blue");
  sf::Color cornflower_blue(100, 149, 237);
  sf::Color dark_slate(30, 34, 42);
  sf::Color *current_color = &cornflower_blue;

  window.setVerticalSyncEnabled(false);
  window.setFramerateLimit(60);

  while (window.isOpen()) {
    while (const auto e = window.pollEvent()) {
      if (e->is<sf::Event::Closed>()) {
        window.close();
      }
      if (const auto *key = e->getIf<sf::Event::KeyPressed>()) {
        switch (key->code) {
        case sf::Keyboard::Key::Escape:
          window.close();
          break;
        case sf::Keyboard::Key::Space:
          current_color = current_color == &cornflower_blue ? &dark_slate
                                                            : &cornflower_blue;
          break;
        default:
          break;
        }
      }
    }
    window.clear(*current_color);
    window.display();
  }
  return 0;
}
