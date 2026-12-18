# Design & Architecture Specification — Orbit Launcher 3D

## 1. Grading Rubric Checklist (4 pts Project + 6 pts Discussion = 10 pts)

| Requirement | Weight | 3D Implementation Plan | Owning Module |
| :--- | :---: | :--- | :--- |
| **Core Loop (Basic Rules)** | **1.00 pt** | 3D inverse-square gravity pulling the satellite toward the planet; dotted trail; planet impact resets attempt; fuel spent on launch (proportional to power) and bursts (`0` fuel = pure gravity coasting); pass through 3 checkpoints. | `Physics`, `Game`, `Visuals` |
| **5 Distinct Levels** | **0.50 pt** | 9 progressive levels (the rubric asks for 5) varying planet mass & radius, fuel budget, 3D checkpoint coordinates/orientations, orbiting moons, and asteroid hazards. | `Level` |
| **Fixed-Timestep Physics & Trajectory Preview** | **0.75 pt** | Fixed `dt = 1.0f / 120.0f` accumulator loop. Before launch, run the exact same gravity step forward *N* steps (including predicted moon motion) to render a dotted 3D preview arc. | `Physics`, `Visuals` |
| **Orbiting Moon** | **0.50 pt** | A lit, cratered sphere orbiting the planet along a circular 3D path, exerting its own 3D inverse-square gravity on the satellite and triggering crash reset on impact. | `Physics`, `Level`, `Renderer` |
| **Mid-Flight Engine Bursts (`T`)** | **0.25 pt** | Pressing `T` during flight applies a short prograde thrust impulse along the current velocity vector, deducts fixed fuel, and triggers a brief exhaust flare visual. | `Game`, `Physics`, `Visuals` |
| **Hazards (Asteroid Belt / Debris)** | **0.25 pt** | Orbiting lumpy 3D asteroids crossing the flight path; sphere-to-sphere collision immediately ends the attempt. | `Level`, `Game`, `Visuals` |
| **Ordered Checkpoints, Attempts & Star Rating** | **0.25 pt** | Strict `1 → 2 → 3` pass order; attempt counter incremented on launch/crash/reset; 1–3 star rating calculated from remaining fuel and attempt count. | `Game`, `HUD` |
| **Fading Dotted Trail & Live Telemetry** | **0.25 pt** | Ring-buffered 3D trail points rendered with `GL_BLEND` alpha fade by age; real-time **Speed** and **Altitude** readouts on the HUD. | `Visuals`, `HUD` |
| **HUD, Pause, Win/Game-Over & Best Score** | **0.25 pt** | 2D orthographic overlay (`gluOrtho2D`) displaying checkpoints, fuel bar, attempts, level, live score; `P` pause, `R` reset, results screen with score breakdown, and persistent `best_score.txt`. | `HUD`, `MenuView`, `Records`, `Game` |
| **3D Bonus** | **Bonus** | Textured, lit planets with atmosphere, 3D satellite model, 3D gravity (`dx, dy, dz`, `sqrt(dx²+dy²+dz²)`), `glutSolidTorus` checkpoint rings, distant 3D camera + orbit controls. | `Renderer`, `Planet`, `Physics`, `Visuals` |
| **Oral Discussion** | **6.00 pts** | Clean modular C++ code, clear variable naming, and team preparedness (see `docs/DISCUSSION_PREP.md`). | All 5 Members |

---

## 2. 3D Coordinate System & Camera Convention

- **World Origin `(0, 0, 0)`**: Center of the planet.
- **Axes (Right-Handed OpenGL)**:
  - `+X`: Right
  - `+Y`: Up (orbital normal axis for flat equatorial Levels 1–2)
  - `+Z`: Out of screen toward the viewer
- **Equatorial Plane**: The `X-Z` plane (`y = 0`). Levels 1–2 keep checkpoints primarily in/near `y = 0` so players learn orbital timing first; Levels 3–5 lift checkpoints out of `y = 0` (`y ≠ 0`) requiring `W` / `S` pitch control.
- **Launch Pad Position**: Fixed initial offset on the `+X` or `-X` side outside the planet's radius (e.g., `(R_planet + launchClearance, 0, 0)`).
- **Aiming Vectors**:
  - `yawDeg` (`←` / `→`): Azimuth angle around `Y` axis.
  - `pitchDeg` (`W` / `S`): Elevation angle out of the `X-Z` plane (clamped to e.g. `[-60°, +60°]`).
  - Unit launch direction:
    ```text
    dir.x = cos(pitch) * cos(yaw)
    dir.y = sin(pitch)
    dir.z = cos(pitch) * sin(yaw)
    initialVelocity = dir * (minSpeed + powerNormalized * (maxSpeed - minSpeed))
    ```

---

## 3. Physics & Mathematical Model

### 3.1 3D Inverse-Square Gravity
For any massive body `b` (the central planet or an orbiting moon) at position `P_b` with gravitational parameter `μ_b = G * M_b`:

```text
dx = P_b.x - P_sat.x
dy = P_b.y - P_sat.y
dz = P_b.z - P_sat.z

distSq = dx*dx + dy*dy + dz*dz
dist   = sqrt(distSq)
```

The acceleration has magnitude `G * M_b / dist²` along the unit vector `(dx, dy, dz) / dist`, so each component is:

```text
accel.x += G * M_b * dx / dist³
accel.y += G * M_b * dy / dist³
accel.z += G * M_b * dz / dist³
```

`dist` never reaches 0 because the satellite crashes on the surface first.

### 3.2 Fixed-Timestep Integration
- **Fixed step**: `FIXED_DT = 1.0f / 120.0f` seconds (`~8.33 ms`).
- **Frame accumulator**: Every frame, `updateGame()` adds the elapsed real time (capped at `0.05f` so a long stall cannot snowball) to an accumulator and runs whole `FIXED_DT` steps.
- **Leapfrog integration** (drift-kick-drift): move half a step, apply gravity sampled there, move the other half:
  ```text
  pos += vel * dt/2
  vel += gravity(pos, time + dt/2) * dt
  pos += vel * dt/2
  ```
  It calculates gravity once per step, like Semi-Implicit Euler, but is second-order. On a stretched 30-second test orbit the worst energy error fell from 4.4% to 0.05%.
- **Smooth drawing**: Screen refreshes rarely line up with physics steps, so `drawnSatellitePos()` and `drawnTime()` blend between the last two steps. Physics never reads the blended values.
- **Frame pacing**: `displayCallback` requests the next frame immediately and VSync makes `glutSwapBuffers()` wait for the monitor.

### 3.3 Trajectory Preview
- `predictTrajectory()` runs 220 steps of the same `stepSatellite()` and `findCrashReason()` used in flight, from the same start, so the preview matches the real path.
- Keep every 5th position as a dot. Stop early where the satellite would hit the planet, the moon, or an asteroid.

### 3.4 Fuel Model
- Total level fuel starts at `level.maxFuel` (e.g., `100.0f`).
- **Launch fuel cost**: Proportional to launch power:
  `launchCost = LAUNCH_BASE_FUEL + power * LAUNCH_POWER_FUEL_SCALE`
  (If `powerNormalized` exceeds available fuel, cap launch power to what remaining fuel allows, or prevent launch if fuel < minimum launch cost—resetting via `R` restores full fuel for a fresh attempt).
- **Mid-flight burst (`T` key)**:
  - Allowed only when `state == FLYING` and `fuel >= BURST_COST` (e.g., `10.0f`) and burst cooldown (`~0.25s`) has elapsed.
  - Adds `BURST_DELTA_V * normalize(vel)` to `vel`.
  - When `fuel <= 0.0f`, `fuel` is clamped to `0.0f` and `T` does nothing — the satellite coasts purely under gravity.

---

## 4. 9-Level Progression Design

| Level | Planet Mass / Radius | Fuel Budget | Checkpoints (`glutSolidTorus`) | Orbiting Moon | Hazards (Asteroids) | Key Skill Taught |
| :---: | :--- | :---: | :--- | :---: | :---: | :--- |
| **1** | Standard (`M = 1.0x`, `R = 2.5`) | Generous (`100`) | 3 rings on equatorial `X-Z` plane (`y = 0`) | None | None | Basic yaw aiming & power control |
| **2** | Heavy (`M = 1.35x`, `R = 2.8`) | Moderate (`90`) | 3 rings on `X-Z` plane at varied radii | None | 3 slow equatorial asteroids | Managing tighter fuel + dodging debris |
| **3** | Standard (`M = 1.1x`, `R = 2.5`) | Moderate (`85`) | 3 **inclined 3D rings** (`y = +3.5, -2.5, +1.5`) | 1 Moon (circular equatorial orbit) | 2 asteroids | Using `W/S` 3D pitch + accounting for moon pull |
| **4** | Dense (`M = 1.5x`, `R = 3.0`) | Tight (`80`) | 3 wide 3D rings (`y ≠ 0`, steeper inclinations) | 1 Moon (tilted orbit) | 5 crossing asteroid belt rocks | Mid-flight `T` bursts + 3D trajectory planning |
| **5** | Massive (`M = 1.8x`, `R = 3.2`) | Strict (`75`) | 3 tricky 3D rings (one behind moon's orbit) | 1 Fast Moon (stronger `M`) | 7 dense belt asteroids | Full mastery: slingshot/avoidance + burst timing |
| **6** | Standard (`M = 1.2x`, `R = 2.6`) | Strict (`75`) | 4 rings, flown in the opposite direction | 1 Moon | 4 asteroids | Aiming away from the default direction |
| **7** | Dense (`M = 1.35x`, `R = 2.7`) | Strict (`72`) | 4 rings, one close to the planet | **2 Moons** on opposite orbits | 3 asteroids | Two extra gravity sources |
| **8** | Giant (`M = 1.5x`, `R = 3.0`) | Tight (`80`) | 4 wide rings above the launch orbit | 1 Moon | 4 asteroids | Raising the orbit with one `T` burst (possible without, but harder) |
| **9** | Black hole (`M = 2.6x`, `R = 1.8`) | Strict (`70`) | 5 narrow rings, more than one full turn | 1 Moon | 6 asteroids | Speed and precision |

*(Exact numeric constants for `G`, planet `M`, ring radii, and initial positions should be tuned in `Level.cpp` during Phase 2/3 playtesting so every level is 100% beatable with a 3-star path.)*

---

## 5. 3D Visuals & Collision Detection

### 5.1 3D Rendering Elements (`Renderer` + `Visuals`)
- **Lighting**: `GL_LIGHT0` is the sun, a directional light from `SUN_DIRECTION` (upper left). Ambient light is nearly zero, as in space, which gives each planet a bright side, a dark side, and a soft edge between them.
- **Textures** (`Textures`, `Noise`): Every texture is painted in code at startup, using all CPU cores. For each pixel, its longitude and latitude give a point on the unit sphere, and 3D Perlin noise at that point gives height, clouds, or lava cracks. Sampling on the sphere instead of on the flat image avoids a seam and stretched poles. Slopes are shaded into the image so mountains and craters look raised on a smooth sphere.
- **Planet** (`Planet`): Drawn in layers: surface, night glow (city lights or lava), clouds, atmosphere, and ice rings for the gas giant.
  - *Night glow* is lit by `GL_LIGHT1`, which shines from opposite the sun, and is added to the surface. It therefore shows only on the dark side.
  - *Atmosphere* is a ring of transparent color around the planet's visible edge, always facing the camera and brighter toward the sun.
- **Moon**: Cratered sphere that always shows the planet the same side, plus a thin line for its orbit.
- **Sky**: A Milky Way texture on a large sphere, 1800 stars of different brightness and color, and the sun's glare. All move with the camera, so they look infinitely far away.
- **Glows** (`Shapes`): Flames, pickups, the sun, and explosions are camera-facing squares with a soft round texture and additive blending (`GL_SRC_ALPHA, GL_ONE`).
- **Meshes**: Spheres, asteroids, stars, and ice rings are compiled once into display lists, so the GPU reuses them every frame.
- **Ship** (`Spacecraft`): The hull, pods, and engine bells are surfaces of revolution: an outline spun around the Z axis. Wings and fins are flat plates, built once and mirrored with `glScalef(-1, 1, 1)`. The hull plates are a painted texture. The ship points along its velocity and is kept upright by building its axes with cross products. Flames are rows of glows that grow during launch and bursts. A crash replaces the ship with an explosion.
- **Black hole** (`Planet`): An unlit black sphere, a camera-facing ring of bent light, and a spinning additive disk of hot gas. It follows the same gravity law as the planets.
- **Fuel cells**: Spinning blue octahedra near the winning path.
- **Checkpoints (`glutSolidTorus`)**:
  - Rendered with `glutSolidTorus(innerTubeRadius, ringRadius, 16, 36)`.
  - Oriented along its normal vector `ring.normal` using axis-angle rotation from default torus normal `(0, 0, 1)` to `ring.normal`.
  - **Color coding**:
    - **Next required ring (`index == nextCheckpoint`)**: Bright pulsing green `(0.1, 1.0, 0.3)`
    - **Future rings (`index > nextCheckpoint`)**: Muted amber/yellow `(0.9, 0.7, 0.2)`
    - **Cleared rings (`index < nextCheckpoint`)**: Faded cyan `(0.2, 0.7, 0.9)`
- **Fading Dotted Trail**: Store up to ~250 `(Vec3 pos, float createdAt)` samples recorded every ~0.04s during flight; draw as GL points or tiny spheres with alpha `1.0f - (age / TRAIL_LIFETIME)` under `GL_BLEND`.
- **Launch Arrow**: Before launch, draw a 3D shaft + cone pointing along `launchDir`, scaled by `powerNormalized` and colored green → yellow → red.

### 5.2 Collision & Checkpoint Rules
- **Planet / Moon Crash**: `distance(sat.pos, body.pos) <= body.radius + sat.radius` → immediate `CRASHED` state (increment attempt counter or require `R` / auto-reset prompt).
- **Asteroid Crash**: `distance(sat.pos, asteroid.pos) <= asteroid.radius + sat.radius` → immediate `CRASHED` state.
- **Out-of-Bounds / Escaped Orbit**: If `distance(sat.pos, origin) > MAX_ORBIT_RADIUS` (e.g., `60.0f`), treat as lost in deep space → prompt/reset attempt.
- **Ordered Torus Ring Pass-Through** (only checks `checkpoints[nextCheckpoint]`):
  - Check segment intersection between `prevPos` and `currPos` against the ring's plane `(ring.pos, ring.normal)`:
    ```text
    d0 = dot(prevPos - ring.pos, ring.normal)
    d1 = dot(currPos - ring.pos, ring.normal)
    // Crossed plane if d0 and d1 have opposite signs (or d1 == 0)
    ```
  - Interpolate crossing point `hitPos = prevPos + (currPos - prevPos) * (abs(d0) / (abs(d0) + abs(d1)))`.
  - Pass succeeds if `distance(hitPos, ring.pos) <= (ring.radius + PASS_TOLERANCE)`.
  - Advance `nextCheckpoint++`; after the last ring, transition to `LEVEL_WON`!

### 5.3 Star Rating & Best Score
- **Star Rating (1–3 Stars)** on level win:
  - **3 Stars**: `attempts <= 2` **and** `fuelRemaining >= 35%` of `maxFuel`
  - **2 Stars**: `attempts <= 5` **and** `fuelRemaining >= 15%` of `maxFuel`
  - **1 Star**: Completed with any remaining attempts/fuel
- **Score** (`struct Score` in `Game.h`): `1000 + rings + cells + fuel * 10 + time - 100 * (attempts - 1)`, never below 100.
  - Ring: 200 at the exact center, falling to 50 at the edge. Fuel cell: 150 points and 5 fuel.
  - Time: `300 - 20 * seconds`, never below 0.
- **Unlocking**: A level opens once the level before it has a best score.
- **Records**: `best_score.txt` holds one best score per level on its first line and one star count per level on its second, so files from versions with fewer levels still load. A missing or damaged file counts as no progress. Older files without stars get one star per finished level.

### 5.4 Sound and Icon
- `Sound` calculates each effect as a `.wav` file in memory: bell notes are fading sine waves, and engines and explosions are smoothed random noise. Windows' `PlaySound` plays one effect at a time.
- `assets/app.rc` embeds `icon.ico` in the `.exe` under the name `GLUT_ICON`, which FreeGLUT also uses for its window.

### 5.5 Menus and Text
- `Menu` lists the entries of the current screen, each with a label and an action. `MenuView` draws that list and finds the entry under the mouse. Keyboard and mouse both end in `activateMenuItem()`, so they cannot behave differently.
- `Ui` asks Windows to draw each letter once into a texture, then draws text as textured rectangles. FreeGLUT's bitmap fonts took about 7 ms per frame on Intel graphics.

---

## 6. Module Architecture & Shared Interface Contracts

Keep dependencies clean and acyclic so all 5 members can work in parallel:

```text
main.cpp      window, input, frame loop
  Renderer    3D scene:  Camera, Planet, Visuals, Spacecraft  ->  Shapes, Textures  ->  Noise
  HUD         in-flight display  ->  Ui
  MenuView    menu screens       ->  Menu, Ui
  Sound       effects            <-  Game sets pendingSound, main.cpp plays it
  Records     best_score.txt
  Game        rules and state    ->  Physics  ->  Level  ->  Math3D
```

`Game`, `Menu`, `Level`, `Physics`, and `Math3D` draw nothing, so the tests run them without a window. All drawing code only reads `GameContext`; only `Game` and `Menu` change it.

### Shared Header Contracts (Agree on these in Phase 1!)
1. **`Math3D.h`**:
   - `struct Vec3 { float x, y, z; };`
   - Inline helpers: `+`, `-`, `*`, `dot(a, b)`, `cross(a, b)`, `length(v)`, `distance(a, b)`, `normalize(v)`, `mix(a, b, t)`, `smoothstep(low, high, x)`, `wrapDegrees(deg)`.
2. **`Level.h`**:
   - `struct Body { Vec3 pos; float radius; float mass; };`
   - `struct MoonConfig { float orbitRadius; float orbitSpeed; float initialAngle; float inclinationDeg; float radius; float mass; };`
   - `struct Checkpoint { Vec3 pos; Vec3 normal; float radius; float tubeRadius; bool passed; };`
   - `struct Asteroid { float orbitRadius; float orbitSpeed; float initialAngle; float yOffset; float radius; };`
   - `struct LevelData { int id; const char* name; Body planet; std::vector<MoonConfig> moons; Vec3 launchPos; float maxFuel; float minSpeed; float maxSpeed; std::vector<Checkpoint> checkpoints; std::vector<Asteroid> asteroids; ... };` plus the planet's name, type, briefing, and `std::vector<FuelCell> fuelCells`.
3. **`Physics.h`**:
   - `Body computeMoonBody(const MoonConfig& moon, float time);`
   - `Vec3 computeAsteroidPos(const Asteroid& asteroid, float time);`
   - `void stepSatellite(const LevelData& level, Vec3& pos, Vec3& vel, float time);`
   - `const char* findCrashReason(const LevelData& level, const Vec3& pos, float time);`
   - `std::vector<Vec3> predictTrajectory(const LevelData& level, const Vec3& launchVelocity);`
4. **`Game.h`**:
   - `enum class GameState { MENU, LEVEL_SELECT, HELP, AIMING, FLYING, PAUSED, CRASHED, LEVEL_WON, CAMPAIGN_WON };`
   - Holds `GameContext` (current level index, `GameState`, satellite `pos`/`vel`/`prevPos`, `fuel`, `attempts`, `nextCheckpoint`, `yawDeg`, `pitchDeg`, `power`, `simTime`, `lastBurstTime`, `trailPoints`, `previewPoints`, `score`, `records`).
   - Exposes `updateGame(ctx, realDt)`, `handleKeyDown(...)`, `handleSpecialKey(...)`, `setState(ctx, state)`, `loadLevel(ctx, index)`, `retryLevel(ctx)`, `isLevelUnlocked(ctx, index)`, `currentLevel(ctx)`, `aimDirection(ctx)`, `drawnSatellitePos(ctx)`, `drawnTime(ctx)`.
5. **Drawing modules**:
   - `renderScene(ctx, camera)` draws the 3D scene, `renderHUD(ctx, width, height)` the flight display, and `renderMenu(ctx, width, height)` the menus.
   - 2D code draws between `beginUi()` and `endUi()`, which switch to `gluOrtho2D` with lighting and depth test off, and back.
