# Viva notes

Short explanations per module, added after each step.

## Step 1 - Window and smoke test

- **GLFW** creates the window, the OpenGL context and gives us keyboard/mouse events (event-driven input, Unit II). It does not draw anything; all drawing is OpenGL.
- We ask for **default hints** so we get a *compatibility* context, where the fixed-function calls (`glBegin`, `glRotatef`, `glLight*`) still work. A *core* profile would remove them.
- **Main loop:** read the window size → `glViewport` → clear colour and depth → set projection and modelview matrices → draw → `glfwSwapBuffers` (double buffering: draw in the back buffer, then show it) → `glfwPollEvents`.
- `glRotatef(angle, 0,0,1)` multiplies the current modelview matrix by a rotation about Z; the angle grows with time, so the triangle spins (animation = transformation that changes every frame).
- Each vertex has its own `glColor3f`; OpenGL **interpolates** colours across the triangle (Gouraud shading).
- `glGetString(GL_RENDERER)` tells us which GPU is drawing. "GDI Generic" would mean a software fallback (no driver).

## Step 2 - Laser tracing (src/core/laser.cpp, collision.cpp)

- The laser stays at one height (y = 1.2), so all its maths is **2D in the XZ plane**: a ray `P + t·d`.
- **Mirror** with yaw θ: tangent `t = (cos θ, −sin θ)`, normal `n = (sin θ, cos θ)` (same as `glRotatef(θ, 0,1,0)` applied to the local +X and +Z axes). As a 2D segment it is `centre ± t·width/2`.
- **Ray vs segment:** solve `P + t·d = A + u·e`. Crossing both sides with `e` removes `u`, crossing with `d` removes `t`: `t = cross(A−P, e)/cross(d, e)`, `u = cross(A−P, d)/cross(d, e)`. Hit if `t > 0` and `0 ≤ u ≤ 1`; `cross(d, e) = 0` means parallel.
- **Reflection:** `r = d − 2(d·n)n` with unit `n`. It flips the part of `d` along the normal and keeps the part along the surface. Only the front face reflects: `d·n < 0` means the beam is coming *towards* the face the normal points out of.
- **Trace loop:** find the nearest hit among mirrors, obstacle boxes (slab method), room walls (exit distance of the room box) and the sensor circle; add a segment; reflect at a mirror front, otherwise stop. `ignore` = the mirror we just left (else we hit it again at t ≈ 0). `maxBounces` stops infinite loops between facing mirrors.
- **Slab method:** a box = overlap of an X-slab and a Z-slab. Inside the box between the *latest entry* and the *earliest exit*; if latest entry > earliest exit, the ray misses.
- **Tests:** 8 tests with an always-on `CHECK` macro (plain `assert` disappears in Release builds). Test 8 proves every level is solvable and does not start solved.
