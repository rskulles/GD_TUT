# 2D Game Development Curriculum (C++20 + SFML 3)

A progressively layered curriculum (Exercise 0 + 20 exercises) designed to build **real, transferable 2D game programming skills**—while keeping strict brakes on scope so you actually *finish* every piece.

---

## Ground Rules ("The Brakes")

1. **Primitives only** (rectangles, circles, lines) until Module 5. Spend zero time in art editors before then.
2. **No "Engine" yet.** Each exercise lives in its own small folder (`ex01_movement/`, `ex02_momentum/`, etc.). Copy or extract helpers *only* after you've written the same code twice and know what shape you actually need.
3. **Prefer flat `struct`s + `std::vector`** over deep OOP inheritance hierarchies (`Entity -> LivingEntity -> Player`).
4. **Follow the 3-step internal ramp** on every exercise:
   - **Warm-Up:** Smallest working version (15–30 min) so you experience the concept or problem firsthand.
   - **Core:** The real-game technique that solves it cleanly.
   - **Optional Stretch:** Strictly bounded extra challenge—*skip guilt-free* if you're ready to move on.
5. **Ship the "Done When" checklist before adding anything extra.** Once Core is done, either move to the next exercise or cap extra tinkering at 30 minutes.

### SFML 3 Quick Notes
- Uses C++17/20, scoped enums (`sf::Keyboard::Key::W`), `sf::Angle` (`sf::degrees()` / `sf::radians()`), and `std::optional`-based `window.pollEvent()`.
- `sf::Sprite` and `sf::Text` require a valid `sf::Texture` / `sf::Font` at construction (no default constructors)—great practice for clean resource lifetimes.
- `sf::FloatRect::findIntersection(other)` returns `std::optional<sf::FloatRect>` for AABB overlaps.
- `sf::PrimitiveType::Quads` was removed in SFML 3; batch quads using `sf::PrimitiveType::Triangles` (6 vertices per quad).
- Guard `vec.normalized()` against zero-length vectors (`vec.lengthSquared() > 0.f`), since normalizing `{0, 0}` triggers an assertion.

---

## Progress Overview

- [x] **Module 1:** The Loop & Moving Things (Exercises 0–3)
- [x] **Module 2:** Lifetimes, Timers & Many Entities (Exercises 4–6)
- [ ] **Module 3:** Worlds, Grids & Cameras (Exercises 7–9)
- [ ] **Module 4:** Platformer Physics & Feel (Exercises 10–11)
- [ ] **Module 5:** Visuals, Audio & Game Feel ("Juice") (Exercises 12–15)
- [ ] **Module 6:** AI, Combat, Architecture & Shipping (Exercises 16–20)

---

## Module 1: The Loop & Moving Things
*Focus: Frame timing, responsive movement, and basic collisions without architecture overhead.*

### Exercise 0: Hello, Cornflower Blue (Toolchain & Window Smoke Test)
* **Concepts:** CMake + SFML 3 build verification, `sf::RenderWindow`, the basic `pollEvent` → `clear` → `display` loop, VSync, discrete key-press events.
* **The Brakes:** 1 tiny `main.cpp`, zero shapes, zero movement—just prove the toolchain works and enjoy the classic Cornflower Blue (`100, 149, 237`) milestone.
* **Steps:**
  - [x] **Warm-Up:** Compile and open an 800×600 window cleared to Cornflower Blue (`sf::Color(100, 149, 237)`) that exits cleanly when clicking the window close button (`sf::Event::Closed`).
  - [x] **Core:** Enable VSync (`window.setVerticalSyncEnabled(true)`) so your CPU doesn't spin at 100%, and handle `Escape` to close the window via `event->getIf<sf::Event::KeyPressed>()`.
  - [x] **Stretch:** Press `Space` to toggle between Cornflower Blue and dark slate (`30, 34, 42`), proving discrete event handling works cleanly.
* **Done When:** It builds cleanly in one command, opens a Cornflower Blue window at idle CPU usage, and closes cleanly via `X` or `Escape`.

### Exercise 1: Window, Delta Time & Clean Movement
* **Concepts:** Game loop, `sf::Clock` / frame `dt`, real-time input (`sf::Keyboard::isKeyPressed`), screen clamping, vector normalization.
* **The Brakes:** 1 `.cpp` file, 1 `sf::RectangleShape`, no velocity/acceleration yet, no obstacles.
* **Steps:**
  - [x] **Warm-Up:** Open an SFML 3 window, handle `sf::Event::Closed`, and move a colored square with WASD/arrows.
  - [x] **Core:** Multiply movement by `dt` (`clock.restart().asSeconds()`), clamp the square inside the window bounds, and normalize the input direction vector (guarding zero length) so diagonal movement isn't 1.41× faster.
  - [ ] **Stretch:** Add a key to cycle framerate limits (`30`, `60`, uncapped) and verify movement speed stays identical.
* **Done When:** Diagonal speed matches cardinal speed, the box never leaves the screen, and changing FPS cap doesn't change speed.

### Exercise 2: Velocity, Acceleration & Friction
* **Concepts:** Separating position from velocity, acceleration curves, max speed, friction/deceleration, cooldown timers.
* **The Brakes:** Still one square in an empty room; use a plain `Player` struct.
* **Steps:**
  - [x] **Warm-Up:** Switch from directly modifying position to updating `velocity` and integrating `position += velocity * dt`.
  - [x] **Core:** Apply acceleration while keys are held, clamp to a max speed, and apply friction/deceleration when input is released so movement has weight and stops cleanly (zeroing tiny leftover velocities).
  - [x] **Stretch:** Add a directional dash impulse on `Space` with a 1-second cooldown timer.
* **Done When:** Movement feels weighty yet snappy, comes to a clean stop without drifting, and feels noticeably better than Exercise 1.

### Exercise 3: Fixed Timestep & Basic Collision (Micro-Pong)
* **Concepts:** Fixed-timestep accumulator loop, why variable `dt` breaks physics/collisions, AABB intersection (`findIntersection`), clean state resets.
* **The Brakes:** No title screen or clickable menus, no audio, no power-ups.
* **Steps:**
  - [x] **Warm-Up:** Bounce a square ball off the 4 window edges and 1 player-controlled paddle using AABB checks.
  - [x] **Core:** Move simulation updates into a **fixed-timestep accumulator** (e.g., `1.f / 60.f` step, capping max frame `dt` to avoid the spiral of death). Add a simple tracking AI paddle, score tracking (console or minimal text), and `R` to reset all state cleanly.
  - [ ] **Stretch:** Adjust the ball's vertical bounce angle based on where it strikes the paddle, and slightly ramp speed on each volley.
* **Done When:** Ball physics behave identically at any framerate, never get trapped inside a paddle, and pressing `R` resets every variable with zero leaked state.

---

## Module 2: Lifetimes, Timers & Many Entities
*Focus: Safely managing dynamic collections of game objects, aiming math, and hitboxes.*

### Exercise 4: Dynamic Spawning & Safe Removal (Coin Catcher)
* **Concepts:** `std::vector` entity management, spawn timers, avoiding iterator invalidation (`std::erase_if` or swap-and-pop), countdown timers.
* **The Brakes:** Top-to-bottom falling objects only; no shooting or waves yet.
* **Steps:**
  - [x] **Warm-Up:** Spawn falling squares at random X positions every 1 second into a `std::vector` and update/draw them.
  - [x] **Core:** Collect overlapping squares to increment score, safely remove collected and off-screen items at the end of the update step, and add a 30-second round timer with clean restart.
  - [x] **Stretch:** Add red hazard squares that subtract 3 seconds when touched.
* **Done When:** Objects spawn, get collected, and clean themselves up cleanly across multiple full rounds with zero crashes or unbounded vector growth.

### Exercise 5: Aiming, Angles & Projectiles (Turret Range)
* **Concepts:** Mouse coordinates (`sf::Mouse::getPosition(window)`), direction vectors (`target - origin`), rotation (`sf::Angle` / `atan2`), fire-rate cooldowns, circle-vs-circle collision.
* **The Brakes:** Stationary turret in center, 1 moving target type, enemies don't shoot back.
* **Steps:**
  - [x] **Warm-Up:** Draw a turret in the center of the window that rotates to face the mouse cursor.
  - [x] **Core:** Left-click spawns bullets traveling along the normalized aim vector (gated by a fire cooldown); spawn drifting circular targets and destroy both bullet and target on circle-vs-circle overlap.
  - [x] **Stretch:** Add a 3-bullet spread shot on right-click and automatic cleanup for off-screen bullets.
* **Done When:** Aiming feels exact, fire rate is cleanly capped, and collisions register accurately against circular targets.

### Exercise 6: Bullet Dodger & Object Pooling
* **Concepts:** High entity counts, **forgiving hitboxes** (collision shape smaller than visual shape), scripted wave timers, fixed-size object pools.
* **The Brakes:** Pure dodging—no shooting back, no health bar (1 hit resets), max 2 bullet patterns (straight + aimed).
* **Steps:**
  - [x] **Warm-Up:** Spawn straight and player-aimed bullets from screen edges; track survival time and reset on hit.
  - [x] **Core:** Shrink the player's collision circle inside their visual square, add a toggle key (`H`) to draw debug hitboxes, and script 3 escalating timed waves over 30 seconds.
  - [x] **Stretch:** Replace dynamic `std::vector` push/erase with a fixed-size **object pool** (e.g., 500 pre-allocated bullets with an `active` bool).
* **Done When:** 500+ bullets run smoothly at a steady framerate, near-misses feel fair thanks to the smaller hitbox, and restart is instant.

---

## Module 3: Worlds, Grids & Cameras
*Focus: Building spaces larger than one screen and separating level data from C++ code.*

### Exercise 7: 2D Grids & Sliding Wall Collision
* **Concepts:** 2D tile grids, grid-to-world and world-to-grid coordinate conversion, **axis-separated AABB vs. tilemap collision**.
* **The Brakes:** Hardcoded small grid (`12×8`) only; no file loading or scrolling camera yet.
* **Steps:**
  - [ ] **Warm-Up:** Hardcode a 2D array of walls (`1`) and floor (`0`), render tiles as colored squares, and place a movable player box inside.
  - [ ] **Core:** Resolve collisions one axis at a time (move X → push out of overlapping solid tiles on X; then move Y → push out on Y) so the player slides smoothly along walls and corners without snagging.
  - [ ] **Stretch:** Compute the min/max tile indices overlapping the player's bounding box so you only check nearby tiles instead of the entire grid.
* **Done When:** You can press diagonally into walls and inner corners and slide cleanly without ever sticking, jittering, or clipping through tiles.

### Exercise 8: Data-Driven Levels & Hot Reloading
* **Concepts:** Separating level design from C++ code, text file parsing (`std::ifstream`), hot-reloading workflow, level transitions.
* **The Brakes:** Plain ASCII `.txt` maps only (`#` wall, `.` floor, `P` spawn, `G` goal)—no Tiled JSON parser yet.
* **Steps:**
  - [ ] **Warm-Up:** Load your tilemap and player spawn position from a `.txt` file on disk.
  - [ ] **Core:** Add an `R` hotkey to reload the `.txt` file at runtime without recompiling, and load a second `.txt` level automatically when touching the goal tile `G`.
  - [ ] **Stretch:** Add a key (`K`) and locked door (`D`) tile pair that opens once the key is picked up.
* **Done When:** You can edit the `.txt` map in your editor, press `R` in the running game to see changes instantly, and play through at least 2 levels.

### Exercise 9: 2D Cameras & HUD Separation (`sf::View`)
* **Concepts:** Worlds larger than the viewport, `sf::View`, smooth camera interpolation (`lerp`), clamping camera to world bounds, world vs. screen/HUD views, `mapPixelToCoords`.
* **The Brakes:** No parallax layers, zoom transitions, or minimaps yet.
* **Steps:**
  - [ ] **Warm-Up:** Load a larger map (e.g., `40×30` tiles) and center an `sf::View` directly on the player.
  - [ ] **Core:** Smoothly lerp the camera toward the player, clamp the view edges so empty space outside the map never appears, and switch to `window.getDefaultView()` at the end of each frame to draw a stationary HUD.
  - [ ] **Stretch:** Convert mouse clicks to world coordinates via `window.mapPixelToCoords()` to highlight or toggle clicked tiles.
* **Done When:** Camera glides smoothly without showing out-of-bounds void, and HUD elements stay pinned to the screen corners.

---

## Module 4: Platformer Physics & Feel
*Focus: Turning basic gravity into crisp, forgiving platformer controls.*

### Exercise 10: Platformer Part 1 — Gravity, Grounding & Jumping
* **Concepts:** Gravity integration, terminal velocity, reliable `isGrounded` detection, single jump, ceiling bonk resolution.
* **The Brakes:** Single fixed jump height, one screen only, no enemies, no sprites.
* **Steps:**
  - [ ] **Warm-Up:** Apply downward gravity and terminal velocity to your tilemap player until it rests cleanly on floor tiles.
  - [ ] **Core:** Track `isGrounded` reliably (no flickering), trigger a Jump impulse on key press (`sf::Event::KeyPressed`) only while grounded, and zero upward velocity when hitting a ceiling.
  - [ ] **Stretch:** Add spike/pit tiles that instantly respawn the player at `P`.
* **Done When:** Standing on floors has zero jitter, jumping works 100% reliably on ground, and double-jumping in midair is impossible.

### Exercise 11: Platformer Part 2 — Making Jumping Feel Great
* **Concepts:** Variable jump height, asymmetric gravity (faster fall), **coyote time**, **jump buffering**, centralized physics tuning constants.
* **The Brakes:** Keep it to one screen and focus purely on the jump—no wall jumps, moving platforms, or combat.
* **Steps:**
  - [ ] **Warm-Up:** Add **variable jump height** (releasing Jump early cuts upward velocity) and apply heavier gravity while falling than while rising.
  - [ ] **Core:** Add **coyote time** (~100ms timer allowing a jump right after stepping off a ledge) and **jump buffering** (~100ms timer remembering a Jump press just before landing so it fires immediately on touchdown).
  - [ ] **Stretch:** Add one-way platforms (pass through from below, land when falling from above).
* **Done When:** Short hops vs. full jumps feel distinct, ledge jumps feel forgiving, and all tuning constants live in one clearly named struct.

---

## Module 5: Visuals, Audio & Game Feel ("Juice")
*Focus: Upgrading primitives into tactile, animated, audio-reactive games without C++ resource bugs.*

### Exercise 12: Safe Asset Management & Basic Audio
* **Concepts:** C++ texture/sound ownership (`sf::Texture` & `sf::SoundBuffer` lifetimes vs. `sf::Sprite` & `sf::Sound`), centralized `AssetManager`, sound playback & music streaming.
* **The Brakes:** Single static sprite only (no animation yet). Use free CC0 assets (e.g., Kenney.nl, jsfxr/bfxr)—spend 0 minutes creating art.
* **Steps:**
  - [ ] **Warm-Up:** Replace a player rectangle with a loaded sprite texture, play a `.wav`/`.ogg` sound on jump/action, and optionally loop a background `sf::Music` track.
  - [ ] **Core:** Build an `AssetManager` storing `sf::Texture`, `sf::SoundBuffer`, and `sf::Font` in `std::unordered_map`s so every asset loads once and references remain valid for the game's lifetime.
  - [ ] **Stretch:** Build a small `SoundPlayer` holding a pool of 8–16 `sf::Sound` instances so rapid sound effects overlap cleanly without cutting each other off.
* **Done When:** Zero textures or sound buffers reload per frame, no white-box (dangling texture) bugs occur, and sounds play cleanly.

### Exercise 13: Sprite Sheets & Animation State Machine
* **Concepts:** Sprite-sheet UV slicing (`sf::IntRect({x, y}, {w, h})`), frame-rate-independent frame timers, animation state transitions, horizontal sprite flipping (`setScale({-1.f, 1.f})` with centered origin).
* **The Brakes:** One animated character only; no blend trees or skeletal rigs.
* **Steps:**
  - [ ] **Warm-Up:** Load a horizontal sprite strip and cycle through its frames on a fixed frame duration timer.
  - [ ] **Core:** Build a reusable `Animator` with `Idle`, `Run`, `Jump`, and `Fall` clips driven by player state/velocity, plus clean horizontal flipping when changing direction.
  - [ ] **Stretch:** Add a non-looping one-shot clip (e.g., `Land` or `Attack`) that automatically returns to `Idle` when finished.
* **Done When:** Character transitions cleanly between states without restarting the current animation every frame, and flips cleanly around its center.

### Exercise 14: Easing, Screen Shake & Hitstop
* **Concepts:** `lerp` and easing curves (`easeOutQuad`, `easeOutBack`, `smoothstep`), **hitstop** (impact freeze frames), trauma-based **screen shake** (zero camera drift).
* **The Brakes:** Keep the underlying game trivially simple (clicking/shooting stationary targets or 1-screen Breakout).
* **Steps:**
  - [ ] **Warm-Up:** Implement `lerp` + 3 easing functions and use them to animate a UI banner sliding in or a target popping/scaling into place.
  - [ ] **Core:** On impact, trigger a 30–50ms **hitstop** freeze (pausing gameplay simulation briefly while still rendering) and a **trauma-based screen shake** that adds bounded random offset around the base camera center and decays smoothly to zero.
  - [ ] **Stretch:** Add a `J` hotkey toggling all juice on/off so you can feel the exact contrast.
* **Done When:** Impacts feel punchy, camera always settles back to its exact resting position after shake, and toggling `J` feels like night and day.

### Exercise 15: Particle Systems & Visual Feedback
* **Concepts:** Lightweight particle emitters (lifetime, velocity spread, gravity, color/alpha/scale interpolation), damage hit-flash feedback, batched rendering with `sf::VertexArray`.
* **The Brakes:** Colored geometric particles only—no custom shaders needed.
* **Steps:**
  - [ ] **Warm-Up:** Spawn 15 small squares on mouse click that burst outward and disappear after 0.4 seconds.
  - [ ] **Core:** Build a configurable `ParticleEmitter` (speed range, angle cone, gravity, fade-out alpha, scale shrink). Wire dust bursts into jumps/landings and add a brief white hit-flash timer on damage.
  - [ ] **Stretch:** Render all active particles in a single draw call using `sf::VertexArray(sf::PrimitiveType::Triangles)` (6 vertices per quad).
* **Done When:** Particle bursts look clean, reuse memory cleanly without leaking, and wire into gameplay events with one function call.

---

## Module 6: AI, Combat, Architecture & Shipping
*Focus: Real gameplay systems, clean decoupling, and finishing an actual shippable micro-game.*

### Exercise 16: Debug Overlays, Patrol AI & Line-of-Sight
* **Concepts:** Toggleable visual debug overlays, AI Finite State Machines (`Patrol -> Chase -> Return`), 2D grid raycasting (DDA / Bresenham) for wall-occluded line-of-sight.
* **The Brakes:** Direct-line movement during chase (no pathfinding around walls yet), 1 guard type, no combat.
* **Steps:**
  - [ ] **Warm-Up:** Add an `F1` debug overlay (drawing hitboxes, velocity vectors, and AI state text above entities) and make 1 guard patrol a loop of waypoints on a tilemap.
  - [ ] **Core:** Implement a 3-state FSM (`Patrol`, `Chase`, `Return`) and a 2D grid raycast from guard to player so walls block detection—draw the sight line (green = clear, red = blocked) in debug mode.
  - [ ] **Stretch:** Add a `Search` state where the guard pauses and looks around at the player's last seen position before returning to patrol.
* **Done When:** Guards patrol cleanly, never spot you through walls, and the `F1` debug overlay makes every AI decision immediately visible.

### Exercise 17: Grid Pathfinding — BFS First, Then A\*
* **Concepts:** Shortest-path graph search on tilemaps, Breadth-First Search (BFS), A\* with Manhattan heuristic & `std::priority_queue`, path following and repath throttling.
* **The Brakes:** 4-directional grid movement only (no navmeshes or diagonal corner-cutting edge cases).
* **Steps:**
  - [ ] **Warm-Up:** On your Exercise 16 tilemap, implement **BFS** from guard tile to player tile and visualize both the visited frontier and the reconstructed path on your debug overlay.
  - [ ] **Core:** Upgrade BFS to **A\*** (adding `g + h` cost with Manhattan distance heuristic) and have the guard walk waypoint-to-waypoint along the path around walls to reach the player's last seen tile.
  - [ ] **Stretch:** Throttle pathfinding so A\* only reruns when the target changes tiles or every 0.25 seconds.
* **Done When:** Guards reliably navigate around multi-wall obstacles without getting stuck, and you can visually compare how many fewer tiles A\* explores than BFS.

### Exercise 18: Combat Fundamentals — Hitboxes, Hurtboxes & Knockback
* **Concepts:** Separating attack **hitboxes** from damageable **hurtboxes**, active attack frames & cooldowns, knockback impulse + friction, invulnerability frames (**i-frames**) with blink feedback.
* **The Brakes:** 1 room, 1 melee attack, 1 enemy type. No inventory, XP, stats screen, or loot drops.
* **Steps:**
  - [ ] **Warm-Up:** Place a stationary training dummy in a room; pressing `Space` activates a temporary melee hitbox in front of the player for 0.15s that damages the dummy's hurtbox once per swing.
  - [ ] **Core:** Add knockback velocity + friction, brief **i-frames** (with alpha/color blink) so hits don't drain HP every frame, and replace/pair the dummy with 1 chasing enemy that can also damage the player.
  - [ ] **Stretch:** Add a directional dodge-dash that grants i-frames during the dash window.
* **Done When:** Each swing hits an enemy at most once, knockback feels chunky, and i-frames prevent unfair instant multi-frame deaths.

### Exercise 19: Decoupling — Event Queue & Data-Driven Config
* **Concepts:** Decoupling gameplay from presentation with a lightweight **Event Queue**, loading gameplay stats from external config files (`key=value` or JSON).
* **The Brakes:** Keep the Event Queue dead simple (e.g., `std::vector<GameEvent>` with `std::variant`, drained once per frame). Do **not** build an ECS framework.
* **Steps:**
  - [ ] **Warm-Up:** Move hardcoded player/enemy tuning values (HP, speed, damage, knockback) into a plain text/JSON config file loaded on startup.
  - [ ] **Core:** Introduce an `EventQueue` where combat emits `EntityDamaged` and `EntityDied` events—and Audio, Particles, Screen Shake, and HUD react independently without combat code knowing they exist.
  - [ ] **Stretch:** Add a second enemy archetype purely by adding a new definition to your config file.
* **Done When:** Adding a new visual/audio reaction to taking damage requires zero edits to collision or combat code.

### Exercise 20: Menus, Persistence & The 3-Minute Capstone
* **Concepts:** **Scene Stack** (`Title`, `Gameplay`, `Pause` overlay, `GameOver`/`Victory`), aspect-ratio letterboxing on window resize, saving/loading persistent high scores & audio settings to disk, standalone Release packaging.
* **The Brakes:** Strict **10–15 hour** (or 2-weekend) time cap. If time gets tight, **cut levels/content—never cut the start screen, pause menu, or win/loss loop**.
* **Steps:**
  - [ ] **Warm-Up (Game Shell):** Build a Scene Stack where `Pause` renders transparently over frozen `Gameplay`, handle `sf::Event::Resized` with letterboxed `sf::View` viewport scaling, and save/load best score + volume to a local file.
  - [ ] **Core (Ship a Real Game):** Pick your favorite prototype from Modules 2–6 and assemble a complete **3-to-5-minute game** (e.g., 5 platformer rooms, 5 combat waves, or a 3-room stealth heist) with Title → Play → Pause → Win/Lose → Replay.
  - [ ] **Stretch:** Build a standalone **Release** binary alongside its `assets/` folder and confirm it runs cleanly outside your IDE.
* **Done When:** Someone else (or future you) can launch the binary, play start-to-finish, pause/mute, quit cleanly, relaunch, and see their high score and volume setting preserved.

---

## Parking Lot: Intentionally Saved for *After* Exercise 20
*Exciting tools that derail unfinished first games—save these for Project #2 or when moving into Godot / Unreal:*
- Custom GLSL / WGSL / Metal shaders (`sf::Shader`, Godot `.gdshader`, Unreal Materials)
- Entity Component Systems (EnTT, Flecs)
- Tiled (`.tmj`) / LDtk map importers
- Physics engines (Box2D)
- In-game debug editors (Dear ImGui)
- Networking / multiplayer synchronization
