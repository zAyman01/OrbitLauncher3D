# Team Workflow & 5-Person Role Division

This guide structures work for a **5-student Computer Graphics team** so everyone contributes meaningful, explainable C++ / OpenGL code without stepping on each other's files or breaking the build.

---

## 1. Realistic 5-Person Role Breakdown & File Ownership

Every file in `src/` has **one primary owner**. Other team members can read any header, but should not directly edit another member's `.cpp` without coordinating.

| Member | Role | Owned Files | Core Responsibilities |
| :---: | :--- | :--- | :--- |
| **Member 1** | **Tech Lead — Physics & Engine Core** | `CMakeLists.txt`<br>`src/main.cpp`<br>`src/Math3D.h`<br>`src/Physics.h`, `src/Physics.cpp`<br>`tests/OrbitTests.cpp` | • `CMakeLists.txt` maintenance + FreeGLUT cross-IDE wiring<br>• FreeGLUT main loop, window reshape, fixed-timestep (`1/120s`) accumulator<br>• `Vec3` math utilities<br>• 3D inverse-square gravity (`dx, dy, dz`), moon gravity, leapfrog integration<br>• Pre-launch trajectory prediction (`predictTrajectory`) |
| **Member 2** | **Gameplay, Controls & Level Designer** | `src/Game.h`, `src/Game.cpp`<br>`src/Level.h`, `src/Level.cpp` | • `GameState` state machine, scoring, and level unlocking (`AIMING`, `FLYING`, `PAUSED`, `CRASHED`, `LEVEL_WON`, `CAMPAIGN_WON`)<br>• Keyboard controls (`←/→` yaw, `W/S` pitch, `↑/↓` power, `Space` launch, `T` burst, `P` pause, `R` reset)<br>• Fuel consumption rules & cooldowns<br>• Ring plane-crossing collision + planet/moon/asteroid crash checks<br>• Designing & playtesting all **9 levels** (masses, radii, 3D rings, moons, asteroids) |
| **Member 3** | **3D Scene, Lighting & Camera** | `src/Renderer.h`, `src/Renderer.cpp`<br>`src/Camera.h`, `src/Camera.cpp`<br>`src/Planet.h`, `src/Planet.cpp`<br>`src/Textures.h`, `src/Textures.cpp`<br>`src/Noise.h`, `src/Noise.cpp` | • OpenGL 3D projection (`gluPerspective`), depth buffer (`GL_DEPTH_TEST`), resize handling<br>• `GL_LIGHT0` sun lighting, materials (`GL_COLOR_MATERIAL`, specular shininess)<br>• `gluLookAt` camera system: mouse-drag + `J/L/I/K` orbit + `C` camera presets (**Overview**, **Top-Down**, **Follow**)<br>• Procedural planet, moon, and sky textures<br>• Planets with clouds, atmosphere, and night glow; moon + its orbit line |
| **Member 4** | **3D Visuals, Rings, Trails & Hazards** | `src/Visuals.h`, `src/Visuals.cpp`<br>`src/Shapes.h`, `src/Shapes.cpp`<br>`src/Spacecraft.h`, `src/Spacecraft.cpp` | • `glutSolidTorus` checkpoint rings oriented to `ring.normal` + color/pulse state (Active/Upcoming/Cleared)<br>• 3D launch arrow (shaft + cone scaled by power and color-graded)<br>• Spaceship model + engine flames<br>• Fading 3D dotted flight trail + predicted trajectory dotted arc<br>• Stars, asteroids, fuel cells, explosion |
| **Member 5** | **2D HUD, Scoring, Persistence & QA** | `src/HUD.h`, `src/HUD.cpp`<br>`src/Ui.h`, `src/Ui.cpp`<br>`src/Menu.h`, `src/Menu.cpp`<br>`src/MenuView.h`, `src/MenuView.cpp`<br>`src/Records.h`, `src/Records.cpp`<br>`src/Sound.h`, `src/Sound.cpp`<br>`assets/`<br>Rubric QA & Playtesting | • 2D orthographic overlay (`gluOrtho2D`) with lighting/depth cleanly toggled<br>• Top HUD: Checkpoint counter (`x/3`), Fuel bar, Attempts, Level name, Live **Speed** & **Altitude**<br>• Title, level select, help, pause, crash, and win screens (stars + score breakdown)<br>• `best_score.txt` save/load persistence<br>• End-to-end rubric testing across all 9 levels & coordinating discussion prep |

---

## 2. Git Collaboration Rules (Preventing Merge Conflicts)

### Branching Strategy
- **`main`**: Always compiles and runs. Never push half-finished code directly to `main`.
- **Feature branches**: Each member branches off `main` using:
  `feature/<member-name>-<short-topic>` (e.g., `feature/ali-physics-step`, `feature/sara-hud-overlay`).
- **Pull Requests / Quick Review**: Before merging into `main`, verify the project builds cleanly via CMake (in CLion, Visual Studio CMake Folder, or terminal) with zero warnings and test at least Level 1 launch + reset.

### Cross-IDE CMake Rule (Zero `.vcxproj` Conflicts!)
Because the project uses `CMakeLists.txt` instead of `.sln` / `.vcxproj` XML files, teammates can freely work in **CLion**, **Visual Studio (Open Folder)**, or **VS Code** without IDE project file conflicts.
- **Rule**: Every `.h`/`.cpp` file is registered in `CMakeLists.txt`. Members 2–5 only edit inside their assigned `.h`/`.cpp` files.
- If a new `.h`/`.cpp` file is ever needed later, coordinate with **Member 1 (Tech Lead)** to add it to `CMakeLists.txt` in one clean commit.

---

## 3. 4-Phase Execution Plan

### Phase 1: Skeleton & Shared Contracts (Ready!)
- [x] `CMakeLists.txt` + FreeGLUT discovery configured for CLion, Visual Studio, and VS Code.
- [x] Shared structs in `Math3D.h`, `Level.h`, `Physics.h`, and `Game.h` (from `docs/DESIGN.md` Section 6) and compiling starter skeleton created in `src/`.
- [ ] Verify every teammate can configure, build, and launch the golden-planet skeleton window on their machine.

### Phase 2: Playable 3D MVP — Core 1.0 pt + 3D Bonus (Days 2–3)
- [x] **Member 1**: `Vec3` math + 3D inverse-square gravity + fixed timestep loop.
- [x] **Member 2**: `AIMING` → `FLYING` → `CRASHED` / `LEVEL_WON` loop + Level 1 data + ordered ring crossing check.
- [x] **Member 3**: Perspective 3D camera + `GL_LIGHT0` + golden `glutSolidSphere` planet + starfield.
- [x] **Member 4**: Satellite sphere + `glutSolidTorus` rings + launch arrow + dotted trail.
- [x] **Member 5**: Minimal 2D HUD (`gluOrtho2D`) showing Checkpoints `0/3`, Fuel %, and `CRASHED / WIN` text.
- **Milestone**: You can aim in 3D, launch, orbit the golden planet, pass 3 torus rings in order, or crash and press `R` to reset.

### Phase 3: All Feature Rubric Points + 5 Levels (Days 4–5)
- [x] **Member 1**: Pre-launch `predictTrajectory()` matching live physics (including moon prediction).
- [x] **Member 2**: Complete Levels 1–5 with distinct planet masses/radii, 3D inclined rings, moon parameters, asteroids, `T` mid-flight burst, and star rating logic.
- [x] **Member 3**: Orbiting moon rendering + `J/L/I/K` / mouse-drag camera orbit + `C` camera presets (**Overview**, **Top-Down**, **Follow**).
- [x] **Member 4**: Fading alpha dotted trail, pulsing active ring highlight, `T` thruster flare, and 3D asteroid models.
- [x] **Member 5**: Full HUD (live Speed & Altitude, Pause screen, Win/Summary screen with stars, `best_score.txt` persistence).

### Phase 4: Tuning, QA & Oral Discussion Rehearsal (Day 6–7)
- [ ] **Member 5** leads full rubric verification: play every level `1 → 9` to confirm each is fair, winnable with 3 stars, and free of collision glitches.
- [ ] Verify edge cases: `0` fuel coasts strictly on gravity; `T` cannot fire at `0` fuel; checkpoints strictly enforce `1 → 2 → 3` (passing ring 2 before ring 1 does NOT count); `P` pauses physics cleanly without `dt` spike on unpause.
- [ ] Run a 15-minute team dry-run using `docs/DISCUSSION_PREP.md` so every member can explain their files and the core 3D OpenGL concepts.
