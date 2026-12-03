# Oral Discussion Prep Guide (6 Points)

In this course, **6 out of 10 points** come from the oral discussion. Evaluators typically ask *how* your OpenGL pipeline, math, and game mechanics work under the hood—and expect every team member to understand both their own files and the overall architecture.

---

## 1. Core OpenGL & Graphics Pipeline Questions

### Q1: How do you draw a 3D scene and a 2D HUD in the same window?
- **Answer**:
  1. First, set `GL_PROJECTION` with `gluPerspective(...)`, switch to `GL_MODELVIEW`, enable `GL_DEPTH_TEST` and `GL_LIGHTING`, set `gluLookAt(...)`, and draw all 3D world objects (stars, planet, moon, rings, satellite, trail).
  2. Next, switch back to `GL_PROJECTION` (`glPushMatrix()` → `glLoadIdentity()` → `gluOrtho2D(0, width, 0, height)`), switch to `GL_MODELVIEW` (`glLoadIdentity()`), **disable `GL_DEPTH_TEST` and `GL_LIGHTING`** so HUD text/bars aren't shaded or occluded by 3D geometry, draw the 2D HUD, then restore state (`glPopMatrix()` and re-enable depth/lighting).

### Q2: Why does the 3D scene look shaded/spherical instead of flat?
- **Answer**: We enable `GL_LIGHTING` and `GL_LIGHT0` (a directional/distant point sun light) along with `GL_COLOR_MATERIAL` and `GL_NORMALIZE`. FreeGLUT's `glutSolidSphere` and `glutSolidTorus` automatically generate surface normals for every vertex, allowing OpenGL's Phong/Gouraud shading (ambient + diffuse + specular components) to create realistic lit and shadowed hemispheres.

### Q3: How does the camera orbit and switch presets (`Overview` / `Top-Down` / `Follow`)?
- **Answer**: Using spherical coordinates `(camDist, camYaw, camPitch)` around a target `lookTarget`:
  ```text
  eye.x = target.x + camDist * cos(camPitch) * sin(camYaw)
  eye.y = target.y + camDist * sin(camPitch)
  eye.z = target.z + camDist * cos(camPitch) * cos(camYaw)
  ```
  Then `gluLookAt(eye.x, eye.y, eye.z, target.x, target.y, target.z, upX, upY, upZ)` builds the view matrix. In **Overview** / **Top-Down**, `target = (0, 0, 0)` (the planet). In **Follow**, `target = satellite.pos` (keeping `(0,1,0)` as up, or handling near-vertical top-down up vector `(0,0,-1)` to avoid gimbal singularity).

### Q4: How do you orient a `glutSolidTorus` checkpoint ring in 3D space?
- **Answer**: `glutSolidTorus` always draws its ring in the local `X-Y` plane with its hole facing `+Z = (0, 0, 1)`. To orient the ring to any arbitrary 3D unit normal `N`:
  1. Translate to `ring.pos`.
  2. Compute the rotation axis `axis = cross((0, 0, 1), N)` and angle `theta = acos(dot((0, 0, 1), N))`.
  3. Call `glRotatef(thetaDeg, axis.x, axis.y, axis.z)` (handling the parallel/anti-parallel edge cases when `N ≈ (0,0,±1)`).

### Q5: How does the fading dotted trail work in OpenGL?
- **Answer**: We enable alpha blending (`glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);`). Each recorded trail point stores `(Vec3 pos, float age)`. When rendering, alpha is `1.0f - (age / maxAge)` passed into `glColor4f(r, g, b, alpha)`, making older points smoothly fade into space.

---

## 2. Physics & Gameplay Math Questions

### Q6: How is 3D inverse-square gravity calculated?
- **Answer**: For each attractor (planet, and moon if enabled), we compute `dx = body.x - sat.x`, `dy = body.y - sat.y`, `dz = body.z - sat.z`, and Euclidean 3D distance `r = sqrt(dx*dx + dy*dy + dz*dz)`. Acceleration magnitude is `a = G * M / (r*r + eps)`, multiplied by the unit vector `(dx/r, dy/r, dz/r)`. Summing planet + moon vectors produces full 3D orbital mechanics.

### Q7: Why use a fixed timestep (`dt = 1/120s`) instead of raw frame delta time?
- **Answer**: Inverse-square gravity changes rapidly near the planet. If frame rate drops (larger `dt`), a variable-timestep integrator takes huge steps near periapsis, causing the satellite to gain fake energy or tunnel through rings/planets. A fixed `dt` accumulator ensures deterministic, reproducible orbits—and lets our **trajectory preview** run the exact same physics step as live flight!

### Q8: How do you guarantee the satellite passes *through* a 3D ring in order (and doesn't skip it at high speed)?
- **Answer**: Instead of only checking point-to-center distance on one frame (which could miss fast satellites), we check the **line segment** `[prevPos, currPos]` against the ring's plane `(ring.pos, ring.normal)`. When the signed distances `d0` and `d1` have opposite signs (meaning the satellite crossed the plane during that sub-step), we interpolate the exact plane-crossing point `hitPos` and verify `distance(hitPos, ring.pos) <= ring.radius + tolerance`. We only test `checkpoints[nextCheckpoint]` so order `1 → 2 → 3` is strictly enforced.

### Q9: What happens when fuel hits zero?
- **Answer**: Launch consumes fuel proportional to power, and each `T` burst consumes a fixed amount. Once `fuel <= 0`, `T` bursts are disabled and the satellite receives zero thrust—it coasts purely under 3D gravitational acceleration from the planet and moon.

---

## 3. Suggested Question Ownership by Team Member

During the discussion, if the TA asks *"Who worked on X?"*, route cleanly to the primary owner while everyone knows the basics:

- **Member 1 (Physics & Core)**: Fixed timestep accumulator, semi-implicit Euler vs standard Euler, 3D gravity vector math, trajectory preview algorithm, FreeGLUT loop.
- **Member 2 (Gameplay & Levels)**: State machine, 3D yaw/pitch launch vectors, ring plane-crossing math, level progression balancing (mass/radius/fuel/hazards).
- **Member 3 (Renderer & Camera)**: `gluPerspective` vs `gluLookAt`, spherical camera math, `GL_LIGHT0` + material shininess, 3D starfield parallax.
- **Member 4 (Visuals)**: `glutSolidTorus` axis-angle alignment, `GL_BLEND` alpha trail fading, launch arrow geometry, thruster flare & asteroid motion.
- **Member 5 (HUD & QA)**: `gluOrtho2D` matrix switching, disabling depth/lighting for 2D overlay, star rating & score formula, `best_score.txt` persistence, edge-case testing.
