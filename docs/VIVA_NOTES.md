# Viva notes

Short explanations per module, added after each step.

## Step 1 - Window and smoke test

- **GLFW** creates the window, the OpenGL context and gives us keyboard/mouse events (event-driven input, Unit II). It does not draw anything; all drawing is OpenGL.
- We ask for **default hints** so we get a *compatibility* context, where the fixed-function calls (`glBegin`, `glRotatef`, `glLight*`) still work. A *core* profile would remove them.
- **Main loop:** read the window size → `glViewport` → clear colour and depth → set projection and modelview matrices → draw → `glfwSwapBuffers` (double buffering: draw in the back buffer, then show it) → `glfwPollEvents`.
- `glRotatef(angle, 0,0,1)` multiplies the current modelview matrix by a rotation about Z; the angle grows with time, so the triangle spins (animation = transformation that changes every frame).
- Each vertex has its own `glColor3f`; OpenGL **interpolates** colours across the triangle (Gouraud shading).
- `glGetString(GL_RENDERER)` tells us which GPU is drawing. "GDI Generic" would mean a software fallback (no driver).
