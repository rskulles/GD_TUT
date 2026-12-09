// Exercise 7: 2D Grids & Sliding Wall Collision
//
// Concepts:
//   - 2D tile grids, grid-to-world and world-to-grid coordinate conversion,
//     and axis-separated AABB vs. tilemap collision.
//
// The Brakes:
//   - Hardcoded small grid (12x8) only; no file loading or scrolling camera
//   yet.
//   - Flat structs + free functions; primitives only.
//
// Warm-Up:
//   - Hardcode a 12x8 2D array of walls (1) and floor (0) (e.g. 64x64 tiles
//     gives a clean 768x512 window—or whatever tile size you like).
//   - Render tiles as colored squares and place a movable player box inside
//     (WASD/arrows, normalized, fixed-timestep loop).
//
// Core:
//   - Resolve collisions ONE AXIS AT A TIME:
//       1. Move player on X -> check overlapping solid tiles -> push out on X
//          (and zero vel.x if you use velocity).
//       2. Move player on Y -> check overlapping solid tiles -> push out on Y
//          (and zero vel.y if you use velocity).
//   - Make sure the player is smaller than a tile (e.g. 40x40 in a 64x64 tile)
//     so squeezing through 1-tile-wide corridors feels smooth and never snags!
//
// Optional Stretch:
//   - Instead of looping over all 12x8 tiles on every collision check, compute
//     the min/max tile column & row overlapping the player's AABB (clamped to
//     grid bounds) and check ONLY those nearby tiles.
//
// Done When:
//   - You can press diagonally into walls, pillars, and inner corners and slide
//     cleanly without ever sticking, jittering, or clipping through tiles.
#include <SFML/Graphics.hpp>
#include <array>
#include<vector>
#include <cstddef>
#include<string_view>
constexpr unsigned int kTileX = 12;
constexpr unsigned int kTileY = 8;
constexpr unsigned int kTileCount = kTileX * kTileY;
constexpr float kTileSize = 64.f;
constexpr std::array<std::string_view,kTileY>kMap={
    "############",
    "#..........#",
    "#.##.......#",
    "#..#.......#",
    "#....P.....#",
    "#.########.#",
    "#..........#",
    "############",
};
enum class TileType { Wall, Floor };
struct Tile {
  TileType type = TileType::Floor;
};

struct Player {
  sf::Vector2f direction{0, 0};
  sf::Vector2f velocity{0, 0};
  sf::FloatRect bounding_box{{0, 0}, {32.f, 32.f}};
  float speed = 100.f;
};

struct GameState {
  sf::Vector2f field_size{kTileX * kTileSize, kTileY *kTileSize};
  std::array<Tile, kTileCount> tiles;
  Player player;
};

// function prototypes
void HandleInputs(GameState &s, sf::RenderWindow &w, float &a);
void HandleRealtimeInputs(GameState &s);
void Update(GameState &s, float dt);
void Render(const GameState &s, const sf::Font &f, sf::RenderTarget &t);
void LoadMap(GameState& state);
int main() {
  GameState state;
  LoadMap(state);
  sf::RenderWindow window(
      sf::VideoMode({static_cast<unsigned int>(state.field_size.x),
                     static_cast<unsigned int>(state.field_size.y)}),
      "EX07: Tile Collision");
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
        a = 0.f;
        s = GameState{};
        LoadMap(s);
        break;
      default:
        break;
      }
    }
  }
}

void HandleRealtimeInputs(GameState &s) {
  s.player.direction = {0, 0};
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
    s.player.direction.y -= 1;
  }

  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
    s.player.direction.x -= 1;
  }

  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
    s.player.direction.y += 1;
  }

  if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
    s.player.direction.x += 1;
  }

  if (s.player.direction.lengthSquared() > 0.f) {
    s.player.direction = s.player.direction.normalized();
  }
}
std::vector<size_t> GetCheckIndicies(const GameState& s){
   auto pos = s.player.bounding_box.position;
   size_t current_index = (static_cast<size_t>(pos.x)/kTileSize) * ((static_cast<size_t>(pos.y)/kTileSize)*kTileX);

   std::vector<size_t> check={current_index,current_index-1,current_index+1, current_index-kTileX, current_index-kTileX-1,current_index-kTileX+1,current_index+kTileX, current_index+kTileX-1,current_index+kTileX+1};
   std::erase_if(check,[&](const size_t& i){return i<0||i>kTileCount||s.tiles[i].type==TileType::Floor;});
  return check;
}

sf::FloatRect TileBounds(size_t row, size_t col){
   return {{col*kTileSize, row*kTileSize},{kTileSize,kTileSize}};
}

void ResolveCollisionX(GameState& s)
{
    (void)s;
}

void ResolveCollisionY(GameState& s)
{
(void)s;
}

void Update(GameState &s, float dt) {
  s.player.velocity = s.player.direction * s.player.speed;
  s.player.bounding_box.position.x += s.player.velocity.x * dt;
  ResolveCollisionX(s);
  s.player.bounding_box.position.y += s.player.velocity.y * dt;
  ResolveCollisionY(s);
}

void Render(const GameState &s, const sf::Font &f, sf::RenderTarget &t) {
  (void)f;
  static sf::RectangleShape tile;
  constexpr sf::Color floor_outline_color(0x00, 0x33, 0x00);
  constexpr sf::Color wall_outline_color(0x33, 0x33, 0x33);
  constexpr sf::Color wall_color(0x88, 0x88, 0x88);
  tile.setSize({kTileSize, kTileSize});
  tile.setOutlineThickness(-2);

  for (size_t i = 0; i < kTileCount; ++i) {
    auto row = i / kTileX;
    auto col = i % kTileX;
    tile.setPosition({col * kTileSize, row * kTileSize});
    auto is_floor = s.tiles[i].type == TileType::Floor;
    tile.setFillColor(is_floor ? sf::Color::Green : wall_color);
    tile.setOutlineColor(is_floor ? floor_outline_color : wall_outline_color);
    t.draw(tile);
  }
  static sf::RectangleShape player;
  player.setFillColor(sf::Color::Blue);
  player.setPosition(s.player.bounding_box.position);
  player.setSize(s.player.bounding_box.size);
  t.draw(player);
}

void LoadMap(GameState& state){
   for(size_t row=0;row<kTileY;++row){
       for(size_t col=0;col<kTileX;++col){
          const auto c = kMap[row][col];
         switch(c){
             case '#':
                 state.tiles[row*kTileX+col].type = TileType::Wall;
                 break;
             case '.':
                 state.tiles[row*kTileX+col].type = TileType::Floor;
                 break;
             case 'P':
                 state.player.bounding_box.position ={col*kTileSize,row*kTileSize};
                 state.tiles[row*kTileX+col].type = TileType::Floor;
                 break;
             default:
                 break;
         }
       }
   }
}
