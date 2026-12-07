#include <SFML/Graphics.hpp>
#include <algorithm>
#include <random>
// Exercise 3: Fixed Timestep & Basic Collision (Micro-Pong)
//
// The Brakes:
//   - No title screen or clickable menus, no audio, no power-ups.
//   - Keep everything in flat structs (e.g., Paddle, Ball, GameState) so
//     pressing R can cleanly reset all state with zero leaked variables.
//
// Warm-Up:
//   - Bounce a square ball off the 4 window edges and 1 player-controlled
//     paddle using AABB checks:
//       if (ball_rect.findIntersection(paddle_rect)) { ... }
//   - Important: after detecting a paddle hit, push the ball OUTSIDE the
//     paddle edge before flipping velocity.x so it can never get trapped
//     oscillating inside the paddle!
//
// Core:
//   - Move simulation updates into a fixed-timestep accumulator loop:
//       constexpr float fixed_dt = 1.f / 60.f;
//       float frame_dt = std::min(clock.restart().asSeconds(), 0.25f);
//       accumulator += frame_dt;
//       while (accumulator >= fixed_dt) {
//         Update(state, fixed_dt);
//         accumulator -= fixed_dt;
//       }
//   - Add a simple tracking AI paddle on the opposite side (moves toward
//     ball.position.y at a capped speed so it's beatable).
//   - Track left/right score (passing left/right wall scores & resets the
//     ball to center), printing score to console or window title.
//   - Handle R to reset all game state cleanly (scores, paddles, ball).
//
// Optional Stretch:
//   - Adjust the ball's vertical bounce angle based on where it strikes the
//     paddle (center = flat, edges = steeper angle), and slightly ramp ball
//     speed on each volley.
constexpr float kBallSize = 8.f;
constexpr float kPaddleWidth = 8.f;
constexpr float kPaddleheight = 48.f;
constexpr float kMargin = 10.f;

struct Paddle {
  float base_velocity = 400.f;
  sf::Vector2f size{kPaddleWidth, kPaddleheight};
  sf::Vector2f direction{0, 0};
  sf::Vector2f position{0, 0};
  sf::Vector2f velocity{0, 0};
};

struct Ball {
  sf::Vector2f direction{0, 0};
  sf::Vector2f position{0, 0};
  sf::Vector2f velocity{0, 0};
  sf::Vector2f size{kBallSize, kBallSize};
  float base_velocity = 200.f;
  float velocity_mult = 1.0f;
  float velocity_inc = 0.1f;
};

enum CurrentState { Serving, Playing };

struct GameState {
  float serve_time = 0.f;
  float max_serve_time = 3.0f;
  CurrentState current_state = Serving;
  sf::Vector2u scores{0, 0};
  unsigned int max_score = 5;
  sf::Vector2f field_size{800, 600};
  Ball ball{.position = (field_size / 2.f)};
  Paddle left_paddle{
      .position = {kMargin + (kPaddleWidth / 2.f), field_size.y / 2.f}};
  Paddle right_paddle{
      .position = {field_size.x - kMargin - (kPaddleWidth / 2.f),
                   field_size.y / 2.f}};
};

void HandleRealTimeEvents(GameState &state);
void Update(GameState &state, const float &dt);
void UpdateBall(Ball &ball, const float &dt);
void UpdatePaddle(Paddle &paddle, const float &dt);
void HandleCollisions(GameState &s);
void KeepPaddleInField(Paddle &p, const float &h);
void RenderObjects(const GameState &state, sf::RenderTarget &target,
                   const sf::Font &font);

void BackToServe(GameState &state);

int main() {
  GameState state;
  sf::Font font = sf::Font("/System/Library/Fonts/Menlo.ttc");
  sf::RenderWindow window(
      sf::VideoMode({static_cast<unsigned int>(state.field_size.x),
                     static_cast<unsigned int>(state.field_size.y)}),
      "EX03 Micro Pong");
  window.setVerticalSyncEnabled(false);
  window.setKeyRepeatEnabled(false);
  window.setFramerateLimit(60);

  auto is_running = true;
  float accumulator = 0.f;

  sf::Clock clock;

  const float fixed_update = 1.f / 60.f;
  while (is_running) {

    while (const auto e = window.pollEvent()) {
      if (e->is<sf::Event::Closed>()) {
        is_running = false;
      } else if (const auto *key = e->getIf<sf::Event::KeyReleased>()) {
        switch (key->code) {
        case sf::Keyboard::Key::Escape:
          is_running = false;
          break;
        case sf::Keyboard::Key::R:
          state = GameState{};
          accumulator = 0.f;
          break;
        default:
          break;
        }
      }
    }
    HandleRealTimeEvents(state);
    float frame_dt = std::min(clock.restart().asSeconds(), 0.25f);
    accumulator += frame_dt;
    while (accumulator >= fixed_update) {
      Update(state, fixed_update);
      HandleCollisions(state);
      accumulator -= fixed_update;
    }
    window.clear();
    RenderObjects(state, window, font);
    window.display();
  }
  window.close();
  return 0;
}

void HandleRealTimeEvents(GameState &state) {
  if (state.current_state == Serving) {
    return;
  }
  state.left_paddle.direction = {0, 0};
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
    state.left_paddle.direction.y -= 1;
  }

  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
    state.left_paddle.direction.y += 1;
  }

  state.right_paddle.direction = {0, 0};
  const float diff = state.ball.position.y - state.right_paddle.position.y;
  state.right_paddle.direction.y = std::clamp(diff / 20.f, -1.f, 1.f);
}

void Update(GameState &state, const float &dt) {
  if (state.current_state == Serving) {
    state.serve_time += dt;
    if (state.serve_time >= state.max_serve_time) {
      state.serve_time = 0.f;
      static std::mt19937 rng{std::random_device{}()};
      std::uniform_real_distribution<float> dist_y(-0.25, 0.25);
      std::uniform_real_distribution<float> dist_x(0, 1);
      state.ball.direction =
          sf::Vector2f(dist_x(rng) > 0.5 ? 1 : -1, dist_y(rng)).normalized();
      state.current_state = Playing;
    }
  } else if (state.current_state == Playing) {
    UpdateBall(state.ball, dt);
    UpdatePaddle(state.left_paddle, dt);
    UpdatePaddle(state.right_paddle, dt);
  }
}

void UpdateBall(Ball &ball, const float &dt) {
  ball.velocity = ball.direction * ball.base_velocity * ball.velocity_mult;
  ball.position += ball.velocity * dt;
}

void UpdatePaddle(Paddle &paddle, const float &dt) {
  paddle.velocity = paddle.direction * paddle.base_velocity;
  paddle.position += paddle.velocity * dt;
}

void HandleCollisions(GameState &s) {
  Ball &ball = s.ball;
  Paddle &player = s.left_paddle;
  Paddle &ai = s.right_paddle;
  auto half_ball_size_x = ball.size.x / 2.f;
  auto half_ball_size_y = ball.size.y / 2.f;

  if ((ball.position.x + half_ball_size_x) > s.field_size.x) {
    s.scores.x += 1;
    BackToServe(s);
    return;
  }

  if ((ball.position.x - half_ball_size_x) < 0) {
    s.scores.y += 1;
    BackToServe(s);
    return;
  }

  sf::FloatRect ball_rect;
  ball_rect.size = ball.size;
  ball_rect.position = ball.position - (ball.size / 2.f);

  sf::FloatRect player_rect;
  player_rect.size = player.size;
  player_rect.position = player.position - (player.size / 2.f);

  sf::FloatRect ai_rect;
  ai_rect.size = ai.size;
  ai_rect.position = ai.position - (ai.size / 2.f);

  KeepPaddleInField(player, s.field_size.y);
  KeepPaddleInField(ai, s.field_size.y);

  if ((ball.position.y - half_ball_size_y) < 0) {
    ball.position.y = half_ball_size_y;
    ball.direction.y *= -1;
  }

  if ((ball.position.y + half_ball_size_y) > s.field_size.y) {
    ball.position.y = s.field_size.y - half_ball_size_y;
    ball.direction.y *= -1;
  }

  if (ball_rect.findIntersection(player_rect)) {
    ball.position.x =
        player_rect.position.x + player_rect.size.x + half_ball_size_x;
    ball.direction.x *= -1.f;
    ball.velocity_mult += ball.velocity_inc;
  }

  if (ball_rect.findIntersection(ai_rect)) {

    ball.position.x = ai_rect.position.x - half_ball_size_x;
    ball.direction.x *= -1.f;
    ball.velocity_mult += ball.velocity_inc;
  }
}

void KeepPaddleInField(Paddle &p, const float &h) {
  const float half_height = p.size.y / 2.f;
  if ((p.position.y - half_height) < 0) {
    p.position.y = half_height;
    p.velocity.y = 0.f;
  }
  if ((p.position.y + half_height) > h) {
    p.position.y = h - (half_height);
    p.velocity.y = 0.f;
  }
}
void RenderObjects(const GameState &state, sf::RenderTarget &target,
                   const sf::Font &font) {
  sf::RectangleShape ball_shape;
  sf::Text score_text(font,
                      std::format("{} - {}", state.scores.x, state.scores.y));
  score_text.setCharacterSize(64);
  score_text.setOrigin(score_text.getLocalBounds().size / 2.f);
  score_text.setPosition(
      {state.field_size.x / 2.f, score_text.getLocalBounds().size.y + 10.f});
  score_text.setFillColor(sf::Color::White);

  ball_shape.setSize(state.ball.size);
  ball_shape.setFillColor(sf::Color::White);
  ball_shape.setOrigin(state.ball.size / 2.f);
  ball_shape.setPosition(state.ball.position);

  sf::RectangleShape player_shape;
  player_shape.setSize(state.left_paddle.size);
  player_shape.setFillColor(sf::Color::White);
  player_shape.setOrigin(state.left_paddle.size / 2.f);
  player_shape.setPosition(state.left_paddle.position);

  sf::RectangleShape ai_shape;
  ai_shape.setSize(state.right_paddle.size);
  ai_shape.setFillColor(sf::Color::White);
  ai_shape.setOrigin(state.right_paddle.size / 2.f);
  ai_shape.setPosition(state.right_paddle.position);

  target.draw(player_shape);
  target.draw(ai_shape);
  target.draw(ball_shape);
  target.draw(score_text);
}

void BackToServe(GameState &state) {
  auto half_size = state.field_size / 2.f;
  state.ball.direction = {0, 0};
  state.ball.velocity = {0, 0};
  state.ball.velocity_mult = 1.f;
  state.ball.position = half_size;
  state.left_paddle.position.y = half_size.y;
  state.right_paddle.position.y = half_size.y;
  state.current_state = Serving;
}
