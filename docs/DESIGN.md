# Design & Architecture Specification — Orbit Launcher 3D

## 1. Grading Rubric Checklist (4 pts Project + 6 pts Discussion = 10 pts)

| Requirement | Weight | 3D Implementation Plan | Owning Module |
| :--- | :---: | :--- | :--- |
| **Core Loop (Basic Rules)** | **1.00 pt** | 3D inverse-square gravity pulling the satellite toward the planet; dotted trail; planet impact resets attempt; fuel spent on launch (proportional to power) and bursts (`0` fuel = pure gravity coasting); pass through 3 checkpoints. | `Physics`, `Game`, `Visuals` |
| **5 Distinct Levels** | **0.50 pt** | 5 progressive levels varying planet mass & radius, fuel budget, 3D checkpoint coordinates/orientations, orbiting moons, and asteroid hazards. | `Level` |
| **Fixed-Timestep Physics & Trajectory Preview** | **0.75 pt** | Fixed `dt = 1.0f / 120.0f` accumulator loop. Before launch, run the exact same gravity step forward *N* steps (including predicted moon motion) to render a dotted 3D preview arc. | `Physics`, `Visuals` |
| **Orbiting Moon** | **0.50 pt** | A lit grey `glutSolidSphere` orbiting the planet along a circular 3D path, exerting its own 3D inverse-square gravity on the satellite and triggering crash reset on impact. | `Physics`, `Level`, `Renderer` |
| **Mid-Flight Engine Bursts (`T`)** | **0.25 pt** | Pressing `T` during flight applies a short prograde thrust impulse along the current velocity vector, deducts fixed fuel, and triggers a brief exhaust flare visual. | `Game`, `Physics`, `Visuals` |
| **Hazards (Asteroid Belt / Debris)** | **0.25 pt** | Orbiting 3D asteroid spheres/rocks crossing the flight path; sphere-to-sphere collision immediately ends the attempt. | `Level`, `Game`, `Visuals` |
| **Ordered Checkpoints, Attempts & Star Rating** | **0.25 pt** | Strict `1 → 2 → 3` pass order; attempt counter incremented on launch/crash/reset; 1–3 star rating calculated from remaining fuel and attempt count. | `Game`, `HUD` |
| **Fading Dotted Trail & Live Telemetry** | **0.25 pt** | Ring-buffered 3D trail points rendered with `GL_BLEND` alpha fade by age; real-time **Speed** and **Altitude** readouts on the HUD. | `Visuals`, `HUD` |
| **HUD, Pause, Win/Game-Over & Best Score** | **0.25 pt** | 2D orthographic overlay (`gluOrtho2D`) displaying checkpoints (`x/3`), fuel bar, attempts, level; `P` pause, `R` reset, results summary screen, and persistent `best_score.txt`. | `HUD`, `Game` |
| **3D Bonus** | **Bonus** | Lit golden `glutSolidSphere` planet, 3D sphere satellite, 3D gravity (`dx, dy, dz`, `sqrt(dx²+dy²+dz²)`), `glutSolidTorus` checkpoint rings, distant 3D camera + orbit controls. | `Renderer`, `Physics`, `Visuals` |
| **Oral Discussion** | **6.00 pts** | Clean modular C++ code, clear variable naming, and team preparedness (see `docs/DISCUSSION_PREP.md`). | All 5 Members |

---

## 2. 3D Coordinate System & Camera Convention

- **World Origin `(0, 0, 0)`**: Center of the golden planet.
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

To prevent numerical blow-up near `dist -> 0` (even though crashes stop simulation at `dist <= R_body + R_sat`), we include a small softening term `epsSq` (e.g., `0.01f`):

```text
accelMag = (G * M_b) / (distSq + epsSq)
accel.x += accelMag * (dx / dist)
accel.y += accelMag * (dy / dist)
accel.z += accelMag * (dz / dist)
```

### 3.2 Fixed-Timestep Integration
- **Fixed step**: `FIXED_DT = 1.0f / 120.0f` seconds (`~8.33 ms`).
- **Frame accumulator**: In `glutIdleFunc` / `glutTimerFunc`, measure frame `deltaTime` (clamped to `<= 0.05f` to avoid spiral-of-death on pauses/window drags), add to `accumulator`, and run `while (accumulator >= FIXED_DT)` steps using **Semi-Implicit Euler** (update velocity first, then position — preserves orbital energy much better than standard Euler):
  ```text
  vel += accel * FIXED_DT
  pos += vel * FIXED_DT
  ```

### 3.3 Trajectory Preview (Before Launch)
- While in the `AIMING` state, compute a virtual copy of `(pos, vel, simTime)` starting from the current launch pad, `yawDeg`, `pitchDeg`, and `power`.
- Run the **exact same `stepPhysics()` function** for `N = 180` to `240` sub-steps (sampling every 4th–6th step into a `previewPoints` list).
- Include the moon's analytic position at `simTime` during prediction so the preview accurately shows gravitational bending from both the planet and the moon.
- Terminate preview early if the predicted point hits the planet or moon surface.

### 3.4 Fuel Model
- Total level fuel starts at `level.maxFuel` (e.g., `100.0f`).
- **Launch fuel cost**: Proportional to launch power:
  `launchCost = level.baseLaunchCost + powerNormalized * level.powerFuelScale`
  (If `powerNormalized` exceeds available fuel, cap launch power to what remaining fuel allows, or prevent launch if fuel < minimum launch cost—resetting via `R` restores full fuel for a fresh attempt).
- **Mid-flight burst (`T` key)**:
  - Allowed only when `state == FLYING` and `fuel >= BURST_COST` (e.g., `10.0f`) and burst cooldown (`~0.25s`) has elapsed.
  - Adds `BURST_DELTA_V * normalize(vel)` to `vel` (if `|vel|` is near zero, uses last facing vector).
  - When `fuel <= 0.0f`, `fuel` is clamped to `0.0f` and `T` does nothing — the satellite coasts purely under gravity.

---

## 4. 5-Level Progression Design

| Level | Planet Mass / Radius | Fuel Budget | Checkpoints (`glutSolidTorus`) | Orbiting Moon | Hazards (Asteroids) | Key Skill Taught |
| :---: | :--- | :---: | :--- | :---: | :---: | :--- |
| **1** | Standard (`M = 1.0x`, `R = 2.5`) | Generous (`100`) | 3 rings on equatorial `X-Z` plane (`y = 0`) | None | None | Basic yaw aiming & power control |
| **2** | Heavy (`M = 1.35x`, `R = 2.8`) | Moderate (`90`) | 3 rings on `X-Z` plane at varied radii | None | 3 slow equatorial asteroids | Managing tighter fuel + dodging debris |
| **3** | Standard (`M = 1.1x`, `R = 2.5`) | Moderate (`85`) | 3 **inclined 3D rings** (`y = +3.5, -2.5, +1.5`) | 1 Moon (circular equatorial orbit) | 2 asteroids | Using `W/S` 3D pitch + accounting for moon pull |
| **4** | Dense (`M = 1.5x`, `R = 3.0`) | Tight (`80`) | 3 wide 3D rings (`y ≠ 0`, steeper inclinations) | 1 Moon (tilted orbit) | 5 crossing asteroid belt rocks | Mid-flight `T` bursts + 3D trajectory planning |
| **5** | Massive (`M = 1.8x`, `R = 3.2`) | Strict (`75`) | 3 tricky 3D rings (one behind moon's orbit) | 1 Fast Moon (stronger `M`) | 7 dense belt asteroids | Full mastery: slingshot/avoidance + burst timing |

*(Exact numeric constants for `G`, planet `M`, ring radii, and initial positions should be tuned in `Level.cpp` during Phase 2/3 playtesting so every level is 100% beatable with a 3-star path.)*

---

## 5. 3D Visuals & Collision Detection

### 5.1 3D Rendering Elements (`Renderer` + `Visuals`)
- **Lighting**: Enable `GL_LIGHTING`, `GL_LIGHT0` (directional/distant sun light from `(+25, +20, +30)`), `GL_COLOR_MATERIAL`, and `GL_NORMALIZE`.
- **Golden Planet**: `glutSolidSphere(planet.radius, 48, 36)` with warm golden diffuse + specular highlight (`glMaterialfv`).
- **Orbiting Moon**: `glutSolidSphere(moon.radius, 28, 20)` in cratered silver-grey, plus a faint thin orbital ring showing its path.
- **Satellite**: Small white `glutSolidSphere(0.32f, 16, 16)` with optional tiny solar-wing/thruster accent and glowing orange flare sphere when `T` burst fires.
- **Checkpoints (`glutSolidTorus`)**:
  - Rendered with `glutSolidTorus(innerTubeRadius, ringRadius, 16, 36)`.
  - Oriented along its normal vector `ring.normal` using axis-angle rotation from default torus normal `(0, 0, 1)` to `ring.normal`.
  - **Color coding**:
    - **Next required ring (`index == nextCheckpoint`)**: Bright pulsing green `(0.1, 1.0, 0.3)`
    - **Future rings (`index > nextCheckpoint`)**: Muted amber/yellow `(0.9, 0.7, 0.2)`
    - **Cleared rings (`index < nextCheckpoint`)**: Faded cyan `(0.2, 0.7, 0.9)`
- **Fading Dotted Trail**: Store up to ~250 `(Vec3 pos, float age)` samples recorded every ~0.04s during flight; draw as GL points or tiny spheres with alpha `1.0f - (age / maxAge)` under `GL_BLEND`.
- **Starfield**: 300–500 deterministically seeded 3D points on a large sphere (`R = 120.0f`) so rotating the camera reveals true 3D parallax.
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
  - Advance `nextCheckpoint++`; when `nextCheckpoint == 3`, transition to `LEVEL_WON`!

### 5.3 Star Rating & Best Score
- **Star Rating (1–3 Stars)** on level win:
  - **3 Stars**: `attempts <= 2` **and** `fuelRemaining >= 35%` of `maxFuel`
  - **2 Stars**: `attempts <= 5` **and** `fuelRemaining >= 15%` of `maxFuel`
  - **1 Star**: Completed with any remaining attempts/fuel
- **Score Formula**: e.g. `levelScore = 1000 + round(fuelRemaining * 10) - (attempts - 1) * 100` (clamped `>= 100`).
- **Best Score**: Persisted locally to `best_score.txt` (per-level or total run best score).

---

## 6. Module Architecture & Shared Interface Contracts

Keep dependencies clean and acyclic so all 5 members can work in parallel:

```text
          Math3D.h  (header-only Vec3 math)
         /    |    \
   Level.h  Physics.h  Visuals.h
       \      |        /
        \   Game.h    /
         /        \
   Renderer.h     HUD.h
         \        /
          main.cpp
```

### Shared Header Contracts (Agree on these in Phase 1!)
1. **`Math3D.h`**:
   - `struct Vec3 { float x, y, z; };`
   - Inline helpers: `+`, `-`, `*`, `dot(a, b)`, `cross(a, b)`, `lengthSq(v)`, `length(v)`, `normalize(v)`, `clamp(val, lo, hi)`.
2. **`Level.h`**:
   - `struct Body { Vec3 pos; float radius; float mass; };`
   - `struct MoonConfig { bool enabled; float orbitRadius; float orbitSpeed; float initialAngle; float inclinationDeg; float radius; float mass; };`
   - `struct Checkpoint { Vec3 pos; Vec3 normal; float radius; float tubeRadius; bool passed; };`
   - `struct Asteroid { float orbitRadius; float orbitSpeed; float initialAngle; float yOffset; float radius; Vec3 currentPos; };`
   - `struct LevelData { int id; const char* name; Body planet; MoonConfig moon; Vec3 launchPos; float maxFuel; float minSpeed; float maxSpeed; std::vector<Checkpoint> checkpoints; std::vector<Asteroid> asteroids; };`
3. **`Physics.h`**:
   - `Vec3 computeGravityAccel(const Vec3& satPos, const Body& planet, const Body* moonOpt);`
   - `void stepSatellite(Vec3& pos, Vec3& vel, const Body& planet, const Body* moonOpt, float dt);`
   - `std::vector<Vec3> predictTrajectory(const LevelData& level, const Vec3& startPos, const Vec3& startVel, float simTime, int steps);`
4. **`Game.h`**:
   - `enum class GameState { MENU, AIMING, FLYING, PAUSED, CRASHED, LEVEL_WON, CAMPAIGN_WON };`
   - Holds `GameContext` (current level index `0..4`, `GameState`, satellite `pos`/`vel`/`prevPos`, `fuel`, `attempts`, `nextCheckpoint`, `yawDeg`, `pitchDeg`, `power`, `simTime`, `burstTimer`, `trailPoints`, `previewPoints`, `bestScores[5]`).
   - Exposes `update(float realDt)`, `handleKeyDown(...)`, `handleSpecialKey(...)`, `resetAttempt()`, `loadLevel(int idx)`.
5. **`Renderer.h` / `Visuals.h` / `HUD.h`**:
   - `Renderer`: Owns `CameraState` (yaw, pitch, distance, preset mode), mouse orbit handlers, OpenGL lighting setup, and calls `Visuals` to draw stars, planet, moon, satellite, rings, trail, launch arrow, and asteroids.
   - `HUD`: Switches to `gluOrtho2D(0, winW, 0, winH)` with lighting & depth test disabled to render crisp bitmap text (`glutBitmapString` / `glutBitmapCharacter`), fuel progress bar, live speed & altitude, pause/win/crash overlays, and star icons.
