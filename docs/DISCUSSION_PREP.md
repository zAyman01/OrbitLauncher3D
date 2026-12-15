# Oral Discussion Prep Guide (6 Points)

In this course, **6 out of 10 points** come from the oral discussion. Evaluators typically ask *how* your OpenGL pipeline, math, and game mechanics work under the hood—and expect every team member to understand both their own files and the overall architecture.

---

## 1. Core OpenGL & Graphics Pipeline Questions

### Q1: How do you draw a 3D scene and a 2D HUD in the same window?
- **Answer**:
  1. First, set `GL_PROJECTION` with `gluPerspective(...)`, switch to `GL_MODELVIEW`, enable `GL_DEPTH_TEST` and `GL_LIGHTING`, set `gluLookAt(...)`, and draw all 3D world objects (stars, planet, moon, rings, satellite, trail).
  2. Next, switch back to `GL_PROJECTION` (`glPushMatrix()` → `glLoadIdentity()` → `gluOrtho2D(0, width, 0, height)`), switch to `GL_MODELVIEW` (`glLoadIdentity()`), **disable `GL_DEPTH_TEST` and `GL_LIGHTING`** so HUD text/bars aren't shaded or occluded by 3D geometry, draw the 2D HUD, then restore state (`glPopMatrix()` and re-enable depth/lighting).

### Q2: Why does the 3D scene look shaded/spherical instead of flat?
- **Answer**: We enable `GL_LIGHTING` and `GL_LIGHT0` (a directional/distant point sun light) along with `GL_COLOR_MATERIAL` and `GL_NORMALIZE`. Every vertex has a surface normal (our own spheres set it with `glNormal3f`; `glutSolidTorus` generates it), allowing OpenGL's Phong/Gouraud shading (ambient + diffuse + specular components) to create realistic lit and shadowed hemispheres.

### Q3: How does the camera orbit and switch presets (`Overview` / `Top-Down` / `Follow`)?
- **Answer**: Using spherical coordinates `(camDist, camYaw, camPitch)` around a target `lookTarget`:
  ```text
  eye.x = target.x + camDist * cos(camPitch) * sin(camYaw)
  eye.y = target.y + camDist * sin(camPitch)
  eye.z = target.z + camDist * cos(camPitch) * cos(camYaw)
  ```
  Then `gluLookAt(eye.x, eye.y, eye.z, target.x, target.y, target.z, upX, upY, upZ)` builds the view matrix. In **Overview** / **Top-Down**, `target = (0, 0, 0)` (the planet). In **Follow**, `target = satellite.pos`. The up vector is the direction of increasing pitch, `(-sin(pitch)*sin(yaw), cos(pitch), -sin(pitch)*cos(yaw))`, because a fixed `(0,1,0)` fails when looking straight down. The shown camera glides toward the wanted one by a share `1 - exp(-speed * dt)` of the distance, which looks the same at any frame rate.

### Q4: How do you orient a `glutSolidTorus` checkpoint ring in 3D space?
- **Answer**: `glutSolidTorus` always draws its ring in the local `X-Y` plane with its hole facing `+Z = (0, 0, 1)`. To orient the ring to any arbitrary 3D unit normal `N`:
  1. Translate to `ring.pos`.
  2. Compute the rotation axis `axis = cross((0, 0, 1), N)` and angle `theta = acos(dot((0, 0, 1), N))`.
  3. Call `glRotatef(thetaDeg, axis.x, axis.y, axis.z)` (handling the parallel/anti-parallel edge cases when `N ≈ (0,0,±1)`).

### Q5: How does the fading dotted trail work in OpenGL?
- **Answer**: We enable alpha blending (`glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);`, additive, so dots glow). Each recorded trail point stores its position and the time it was created, so `age = simTime - createdAt`. When rendering, alpha is `1.0f - (age / TRAIL_LIFETIME)` passed into `glColor4f(r, g, b, alpha)`, making older points smoothly fade into space.

### Q6: Where do the planet textures come from?
- **Answer**: From our code; there are no image files. For each pixel of a 1024×512 map we convert longitude and latitude to a point on the unit sphere and sample 3D Perlin noise there. Adding several layers of noise, each finer and weaker (fractal noise), gives natural-looking terrain. We color by height, for example water, sand, forest, and snow. Because we sample on the sphere, the left and right edges match and the poles are not distorted.

### Q7: How is a texture placed on a sphere, and what are mipmaps for?
- **Answer**: Each vertex has `glTexCoord2f(u, v)`, with `u` as longitude and `v` as latitude, both 0 to 1. OpenGL interpolates them across each triangle and multiplies the texture color by the lighting (`GL_MODULATE`). Mipmaps are smaller copies of the texture (`gluBuild2DMipmaps`); using them for distant planets prevents flickering.

### Q8: How do the atmosphere and city lights work without shaders?
- **Answer**: The atmosphere is a transparent ring drawn around the planet's visible edge, facing the camera and brighter on the sun side. City lights and lava are a second drawing of the sphere, lit only by `GL_LIGHT1` from opposite the sun and added to the picture with `glBlendFunc(GL_ONE, GL_ONE)`. Where the sun shines, that light gives 0, so nothing is added.

### Q9: Why display lists?
- **Answer**: A sphere has about 9,000 vertices. With `glBegin/glEnd` the CPU would send them all every frame. A display list records the commands once and `glCallList` replays them from the driver's memory.

### Q10: How is the spaceship built without a 3D model file?
- **Answer**: The round parts are surfaces of revolution. We list a few radii along the Z axis and connect circles of those radii with triangle strips. The normal comes from the slope of the outline. Wings are flat polygons with a small thickness, drawn once and mirrored. To place the ship we build three perpendicular axes from its velocity with two cross products and pass them to `glMultMatrixf`.

### Q11: How are the sounds made?
- **Answer**: We calculate 22,050 samples per second. A ring chime is `sin(2*PI*frequency*time)` multiplied by a decaying exponential. An engine or explosion is random noise passed through a simple low-pass filter, which turns hiss into rumble. We add a `.wav` header in memory and give it to Windows' `PlaySound`.

---

## 2. Physics & Gameplay Math Questions

### Q12: How is 3D inverse-square gravity calculated?
- **Answer**: For each attractor (planet and every moon), we compute `dx = body.x - sat.x`, `dy = body.y - sat.y`, `dz = body.z - sat.z`, and Euclidean 3D distance `r = sqrt(dx*dx + dy*dy + dz*dz)`. Acceleration magnitude is `a = G * M / (r*r)`, multiplied by the unit vector `(dx/r, dy/r, dz/r)`, which is why the code divides by `r*r*r`. Summing planet + moon vectors produces full 3D orbital mechanics.

### Q13: Why use a fixed timestep (`dt = 1/120s`) instead of raw frame delta time?
- **Answer**: Inverse-square gravity changes rapidly near the planet. If frame rate drops (larger `dt`), a variable-timestep integrator takes huge steps near periapsis, causing the satellite to gain fake energy or tunnel through rings/planets. A fixed `dt` accumulator ensures deterministic, reproducible orbits—and lets our **trajectory preview** run the exact same physics step as live flight!

### Q14: Which integrator do you use, and why not Euler?
- **Answer**: Leapfrog (drift-kick-drift): move half a step, apply the gravity found there for a full step, then move the other half. Euler uses gravity from the *start* of the step, so every step is slightly wrong in the same direction. Sampling in the *middle* cancels most of that error for the same cost: one gravity calculation per step. On our stretched test orbit the energy error fell from 4.4% to 0.05%.

### Q15: The physics runs at 120 Hz but the screen at 60 or 144 Hz. Why doesn't the motion stutter?
- **Answer**: Some frames contain no physics step and others contain one or more, so drawing the raw position looks jerky. We draw a blend of the last two physics positions, based on how much unspent time is in the accumulator (`drawnSatellitePos()`). VSync keeps the frames themselves evenly spaced.

### Q16: How do you guarantee the satellite passes *through* a 3D ring in order (and doesn't skip it at high speed)?
- **Answer**: Instead of only checking point-to-center distance on one frame (which could miss fast satellites), we check the **line segment** `[prevPos, currPos]` against the ring's plane `(ring.pos, ring.normal)`. When the signed distances `d0` and `d1` have opposite signs (meaning the satellite crossed the plane during that sub-step), we interpolate the exact plane-crossing point `hitPos` and verify `distance(hitPos, ring.pos) <= ring.radius + tolerance`. We only test `checkpoints[nextCheckpoint]` so the order is strictly enforced.

### Q17: What happens when fuel hits zero?
- **Answer**: Launch consumes fuel proportional to power, and each `T` burst consumes a fixed amount. Once `fuel <= 0`, `T` bursts are disabled and the satellite receives zero thrust—it coasts purely under 3D gravitational acceleration from the planet and moon.

---

## 3. Suggested Question Ownership by Team Member

During the discussion, if the TA asks *"Who worked on X?"*, route cleanly to the primary owner while everyone knows the basics:

- **Member 1 (Physics & Core)**: Fixed timestep accumulator, leapfrog vs Euler, 3D gravity vector math, trajectory preview algorithm, FreeGLUT loop.
- **Member 2 (Gameplay & Levels)**: State machine, 3D yaw/pitch launch vectors, ring plane-crossing math, level progression balancing (mass/radius/fuel/hazards), score formula, level unlocking.
- **Member 3 (Renderer & Camera)**: `gluPerspective` vs `gluLookAt`, spherical camera math, `GL_LIGHT0` sunlight, procedural textures, atmosphere, night glow.
- **Member 4 (Visuals)**: `glutSolidTorus` axis-angle alignment, `GL_BLEND` alpha trail fading, launch arrow geometry, additive glows, explosion, display lists, asteroid meshes, spaceship model.
- **Member 5 (HUD & QA)**: `gluOrtho2D` matrix switching, disabling depth/lighting for 2D overlay, font texture, menu design, sound synthesis, `best_score.txt` persistence, edge-case testing.
