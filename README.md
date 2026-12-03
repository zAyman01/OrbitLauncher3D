# Orbit Launcher 3D (Idea 17 — 3D Bonus Edition)

A 3D C++ / OpenGL / FreeGLUT orbital mechanics puzzle game built for our Computer Graphics course (**Project: 4 pts + Oral Discussion: 6 pts = 10 pts**).

Launch a satellite from orbit around a golden 3D planet, guide it sequentially through 3 glowing 3D torus checkpoint rings (`1 → 2 → 3`), avoid crashing into the planet, orbiting moons, and asteroid belts, and manage your fuel budget across 5 progressively harder 3D levels.

---

## Controls

| Input | Action |
| :--- | :--- |
| `←` / `→` | Adjust launch **yaw** angle (horizontal aim) |
| `W` / `S` | Adjust launch **pitch / inclination** angle (vertical aim, essential in Levels 3–5) |
| `↑` / `↓` | Adjust launch **power** (determines initial speed & launch fuel cost) |
| `Space` | Launch satellite (or advance from win/game-over screen) |
| `T` | Fire short mid-flight **engine burst** along velocity vector (consumes fuel) |
| `P` | Pause / Resume simulation |
| `R` | Reset current attempt / restart level |
| Mouse Drag or `J` / `L` / `I` / `K` | Orbit camera around the 3D scene |
| `C` | Cycle camera presets (**Overview** → **Top-Down** → **Follow Satellite**) |

---

## Quick Start (CMake + FreeGLUT)

Works out of the box in **CLion**, **Visual Studio 2022 (Open Folder)**, and **VS Code** — no `.sln`/`.vcxproj` files or manual FreeGLUT setup needed (CMake auto-detects local FreeGLUT or builds `v3.8.0` via `FetchContent`).

- **CLion**: Open `OrbitLauncher3D` (`File → Open...`) → press **Run (`Shift+F10`)**.
- **Visual Studio 2022**: Open `OrbitLauncher3D` (**Open a local folder**) → select `OrbitLauncher3D.exe` → press **F5**.

See **[Team Setup Guide (`docs/SETUP.md`)](docs/SETUP.md)** for full install steps and Git rules.

---

## Project Directory Structure

```text
OrbitLauncher3D/
├── .gitignore                # CLion, CMake, Visual Studio, and runtime score ignores
├── CMakeLists.txt            # Cross-IDE CMake build config (C++17 + OpenGL + FreeGLUT)
├── README.md                 # Project overview and controls
├── docs/
│   ├── SETUP.md              # Simple Visual Studio, CLion, and Git setup guide
│   ├── DESIGN.md             # Rubric mapping, 3D physics math, 5 levels, & module contracts
│   ├── TEAM_WORKFLOW.md      # 5-person team roles, file ownership, Git rules & milestones
│   └── DISCUSSION_PREP.md    # 6-pt oral discussion Q&A guide and topic ownership
├── libs/
│   └── freeglut/
│       └── README.txt        # Instructions if placing FreeGLUT locally in libs/freeglut/
└── src/                      # Phase 1 compiling C++ skeleton (14 modular files)
    ├── main.cpp              # FreeGLUT init, callbacks, fixed-timestep loop
    ├── Math3D.h              # Vec3 math utilities
    ├── Physics.h / .cpp      # 3D inverse-square gravity & trajectory prediction
    ├── Level.h / .cpp        # Level data structs & 5-level definitions
    ├── Game.h / .cpp         # Game state machine, controls, collisions, scoring
    ├── Renderer.h / .cpp     # 3D scene, GL_LIGHT0, golden planet, moon, camera
    ├── Visuals.h / .cpp      # Torus rings, trails, launch arrow, satellite, asteroids
    └── HUD.h / .cpp          # 2D orthographic HUD, fuel bar, telemetry, overlays
```

---

## Documentation Index

- **[Team Setup (`docs/SETUP.md`)](docs/SETUP.md)** — What tools to install (Visual Studio / CLion / Git) and how to build & run.
- **[Design & Architecture (`docs/DESIGN.md`)](docs/DESIGN.md)** — Complete grading rubric breakdown, 3D gravity & trajectory prediction math, 5-level progression design, collision rules, and shared module interfaces.
- **[Team Workflow (`docs/TEAM_WORKFLOW.md`)](docs/TEAM_WORKFLOW.md)** — Realistic 5-person division of work, file ownership boundaries, Git branching workflow, and 4-phase sprint plan.
- **[Discussion Prep (`docs/DISCUSSION_PREP.md`)](docs/DISCUSSION_PREP.md)** — Technical Q&A cheat-sheet covering OpenGL rendering, lighting, physics integration, and 3D collision math for the 6-point oral defense.
