# Team Setup Guide

## Visual Studio 2022 (Teammates)

### 1. Install
1. **Git for Windows**: https://git-scm.com/download/win
2. **Visual Studio 2022 Community**: https://visualstudio.microsoft.com/vs/community/
   - Check the **Desktop development with C++** workload (includes **C++ CMake tools for Windows**).
3. **FreeGLUT**: No manual download needed — CMake fetches and builds FreeGLUT `v3.8.0` automatically on the first configure (requires internet once).

### 2. Build & Run
1. `git clone <repo-url>`
2. Open Visual Studio → **Open a local folder** → select `OrbitLauncher3D`.
3. Wait for the initial CMake configure to finish.
4. Select `OrbitLauncher3D.exe` in the toolbar and press **F5**.

> Optional: If you prefer a classic `.sln`, run `cmake -B build-vs` once to generate a local git-ignored `build-vs/OrbitLauncher3D.sln`.

---

## CLion
1. **File → Open** → select the `OrbitLauncher3D` folder.
2. Select `OrbitLauncher3D` and press **Run (`Shift+F10`)**. *(If FreeGLUT is in a custom path, add `-DFREEGLUT_ROOT=C:/path/to/freeglut` under CMake options.)*

---

## Quick Git Rules
- Never push directly to `main`.
- Branch off `main` as `feature/<your-name>-<task>` (see [TEAM_WORKFLOW.md](TEAM_WORKFLOW.md)).
- Verify a clean build before opening a Pull Request.
