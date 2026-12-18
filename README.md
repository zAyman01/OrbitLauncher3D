# Orbit Launcher 3D (Idea 17 — 3D Bonus Edition)

A 3D C++ / OpenGL / FreeGLUT orbital mechanics puzzle game built for our Computer Graphics course (**Project: 4 pts + Oral Discussion: 6 pts = 10 pts**).

Launch a ship around a planet, guide it through 3 to 5 glowing rings in order, and avoid the planet, its moons, and drifting asteroids. Each of the 9 levels has its own world: golden desert Aurum, red Rubra, ocean planet Thalassa, ringed gas giant Jovara, lava world Ignis, frozen Glacia, toxic Virella, blue giant Nerida, and a black hole called The Maw. The program creates all textures and sounds in code at startup. The only image file is the icon.

Finish a level to unlock the next one. Scores and stars (up to 27) are saved in `best_score.txt`.

---

## Controls

| Input | Action |
| :--- | :--- |
| `←` / `→` | Adjust launch **yaw** angle (horizontal aim) |
| `W` / `S` | Adjust launch **pitch / inclination** angle (vertical aim, essential in Levels 3–5) |
| `↑` / `↓` | Adjust launch **power** (determines initial speed & launch fuel cost) |
| `Space` | Launch satellite |
| `T` | Fire short mid-flight **engine burst** along velocity vector (consumes fuel) |
| `P` | Pause / Resume simulation |
| Menus | `↑` / `↓` and `Enter` or `Space`, or the mouse |
| `R` | Reset current attempt / restart level |
| `1`–`9` | Jump to any level, even a locked one (for demos and testing) |
| `Esc` | Pause while flying, go back in menus, quit from the title screen |
| `F` | Full screen on / off |
| `M` | Sound on / off |
| Mouse Drag or `J` / `L` / `I` / `K` | Orbit camera around the 3D scene |
| Mouse wheel or `+` / `-` | Zoom the camera |
| `0` | Reset the current camera preset |
| `C` | Cycle camera presets (**Overview** → **Top-Down** → **Follow Satellite**) |

---

## Scoring

| Points | For |
| :--- | :--- |
| 1000 | Finishing the level |
| 50–200 per ring | Passing close to the ring's center |
| 150 per fuel cell | Collecting the blue cells (each also refills 5 fuel) |
| 10 per unit | Fuel left at the end |
| Up to 300 | Fast flight: 20 points lost per second |
| −100 per retry | Every attempt after the first |

Stars: 3 for at most 2 attempts with 35% fuel left, 2 for at most 5 attempts with 15% fuel left, otherwise 1.

---

## Quick Start (CMake + FreeGLUT)

Works out of the box in **CLion**, **Visual Studio 2022 (Open Folder)**, and **VS Code** — no `.sln`/`.vcxproj` files or manual FreeGLUT setup needed (CMake auto-detects local FreeGLUT or builds `v3.8.0` via `FetchContent`).

- **CLion**: Open `OrbitLauncher3D` (`File → Open...`) → press **Run (`Shift+F10`)**.
- **Visual Studio 2022**: Open `OrbitLauncher3D` (**Open a local folder**) → select `OrbitLauncher3D.exe` → press **F5**.

Run the physics and game-rule tests with `ctest` from the build folder, or run the `OrbitTests` target.

See **[Team Setup Guide (`docs/SETUP.md`)](docs/SETUP.md)** for full install steps and Git rules.

---

## Project Directory Structure

```text
OrbitLauncher3D/
├── CMakeLists.txt            # Build config (C++17 + OpenGL + FreeGLUT)
├── README.md                 # Project overview and controls
├── assets/                   # Game icon
├── submission/               # Report and presentation (PDF) with their HTML sources
├── docs/
│   ├── SETUP.md              # Visual Studio, CLion, and Git setup
│   ├── DESIGN.md             # Rubric mapping, physics math, levels, module contracts
│   ├── TEAM_WORKFLOW.md      # Team roles, file ownership, Git rules
│   └── DISCUSSION_PREP.md    # Oral discussion Q&A
├── src/
│   ├── main.cpp              # Window, callbacks, frame loop
│   ├── Math3D.h              # Vec3 and angle helpers
│   ├── Physics.h / .cpp      # Gravity, integration, collisions, trajectory preview
│   ├── Level.h / .cpp        # Level data structs and the 9 levels
│   ├── Game.h / .cpp         # State machine, controls, checkpoints, pickups, scoring, unlocking
│   ├── Menu.h / .cpp         # What each menu offers and what its entries do
│   ├── Renderer.h / .cpp     # OpenGL setup, sunlight, sky, drawing order
│   ├── Camera.h / .cpp       # Orbit camera, presets, smooth movement
│   ├── Planet.h / .cpp       # Planet, clouds, atmosphere, ice rings, moon
│   ├── Textures.h / .cpp     # Paints all textures at startup
│   ├── Noise.h / .cpp        # Perlin noise and craters used by the textures
│   ├── Shapes.h / .cpp       # Sphere and asteroid meshes, glow drawing
│   ├── Visuals.h / .cpp      # Stars, rings, trail, arrow, pickups, asteroids, explosion
│   ├── Spacecraft.h / .cpp   # The ship: hull, wings, engines, lights, exhaust
│   ├── Sound.h / .cpp        # Calculates and plays the sound effects
│   ├── Ui.h / .cpp           # 2D text, bars, and stars
│   ├── HUD.h / .cpp          # In-flight display
│   ├── MenuView.h / .cpp     # Draws the menus and finds the entry under the mouse
│   └── Records.h / .cpp      # Saves and loads best_score.txt
└── tests/
    └── OrbitTests.cpp        # Window-free physics and game-rule tests
```

---

## Documentation Index

- **[Team Setup (`docs/SETUP.md`)](docs/SETUP.md)** — What tools to install (Visual Studio / CLion / Git) and how to build & run.
- **[Design & Architecture (`docs/DESIGN.md`)](docs/DESIGN.md)** — Complete grading rubric breakdown, 3D gravity & trajectory prediction math, 9-level progression design, collision rules, and shared module interfaces.
- **[Team Workflow (`docs/TEAM_WORKFLOW.md`)](docs/TEAM_WORKFLOW.md)** — Realistic 5-person division of work, file ownership boundaries, Git branching workflow, and 4-phase sprint plan.
- **[Discussion Prep (`docs/DISCUSSION_PREP.md`)](docs/DISCUSSION_PREP.md)** — Technical Q&A cheat-sheet covering OpenGL rendering, lighting, physics integration, and 3D collision math for the 6-point oral defense.
