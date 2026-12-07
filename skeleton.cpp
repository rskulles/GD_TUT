#include <SFML/Graphics.hpp>

struct GameState {
  sf::Vector2f field_size;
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
      "EXCC: Name");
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
  (void)s;
  (void)w;
  (void)a;
}

void HandleRealtimeInputs(GameState &s, sf::RenderWindow &w) {
  (void)s;
  (void)w;
}

void Update(GameState &s, float dt) {
  (void)s;
  (void)dt;
}

void HandleCollisions(GameState &s) { (void)s; }

void Render(const GameState &s, const sf::Font &f, sf::RenderTarget &t) {
  (void)s;
  (void)f;
  (void)t;
}
