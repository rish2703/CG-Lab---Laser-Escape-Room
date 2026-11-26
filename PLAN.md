# PLAN.md — Laser Escape Room (OpenGL Mini Project, solo build)

> **Instructions to Claude Code (read this box first).**
>
> 1. This file is the single source of truth. Read **all of it** before writing code. One person (the "student") is building this alone, on a **fresh machine with no OpenGL tooling installed**.
> 2. **Session routine.** You have no memory between sessions. At the start of every session: read `PLAN.md` and `docs/PROGRESS.md`, say which step is next, and continue from there. At the end of every step: update `docs/PROGRESS.md` (current step, decisions made, known issues) and commit.
> 3. Work **one step at a time** (Section 11). After each step: build, run the tests, tell the student exactly what to look at on screen, and **wait for their confirmation** of the "Acceptance" line before starting the next step.
> 4. **You cannot see the game window.** For anything visual, ask the student to run it and describe it, paste console output, or paste a screenshot. Add debug text or debug drawing where it helps (Section 13).
> 5. **Install policy** (Section 5): try to install missing tools from the terminal when that is normal and safe (winget, brew, apt). Tell the student what you are about to install and why. **Ask first** for anything large (over about 500 MB, e.g. Visual Studio Build Tools) or anything that needs admin rights. If a command cannot be run from the terminal, or fails, **stop and give the student numbered, click-by-click manual instructions with download links, then wait** for them to say it is done and re-run the check. Never skip or work around a missing prerequisite silently.
> 6. Keep the code **simple, readable and well commented**. The student must be able to explain every line in a viva. Plain C++ over clever abstractions. Do not add libraries that are not listed in Section 6 without asking.
> 7. The **hard parts** (laser tracing, viewing matrices, lighting, picking, collision, beam drawing, audio, tests) are specified in detail in **Section 9**. Read the relevant subsection before implementing each one, and follow the maths and pitfalls given there.
> 8. If a step fails twice, follow the "stuck protocol" in Section 13 instead of rewriting everything.

---

## 1. Project in one paragraph

**Title:** Laser Escape Room: An Immersive 3D Puzzle Game in OpenGL

The player is inside a dark 3D room with a flashlight. A laser emitter is fixed on one wall and a sensor on another. The mirrors stand on fixed stands; the player aims at a mirror and rotates it, so the beam bounces around a pillar to the sensor. When the sensor is hit, a door slides open, the room lights come on and the player walks into the exit. There is **one main level** (a second level is an optional extension). The room is dressed like a real lab (desk, crates, pipes, a spinning ceiling fan, a warning beacon) so it feels like a place, not a test scene. The light physics is deliberately simple: mirror reflection only, in a flat plane at constant height.

Story line (for the report and PPT): *"The lab's power has failed. Redirect the emergency laser to the sensor to restore power and unlock the exit."*

**Application framing (the teacher wants a real-world application, course outcome CO4):** present the project as an **interactive optics trainer for school students**, delivered as an escape room. Students learn the law of reflection (angle of incidence = angle of reflection) by doing it. The same principle is used in periscopes, laser security alarms, solar mirror concentrators and optical/laser communication. This framing must be **visible in the product itself**, not only in the slides: see the physics readout and the real-world line on the title and ending screens in Step 14. Use the same wording in the PPT, report and poster (problem statement: students find optics abstract; our solution: a hands-on 3D trainer).

---

## 2. Academic context (why the project looks like this)

- **Course:** CS373IA, Computer Graphics and Virtual Reality (Semester VII, RV College of Engineering). This is the **Lab mini project**.
- **Team:** the rule says teams of 2, but this is being done by **one student**. The scope below has been sized for one person.
- **Evaluation:** 2 phases plus a **report**. Lab CIE (50) includes "Mini project with report [2 phase]" = 20 marks. Lab SEE (50) = design and development of the project (20) + presentation of the working model (20) + viva voce (10). A **poster** and a **report** are also submitted.
- **Mandatory features of the mini project:**
  1. The **3 I's**: Immersive, Interactive, Imaginative.
  2. **Modelling of 3D objects**.
  3. **Animation and 3D transformations must be shown.**
  4. A **light source must be used.**
  5. **Sound effects** are optional but add value.
- **Technology:** OpenGL (the professor prefers it because it is in the syllabus; Unity would also have been accepted).

### Requirement to feature mapping

| Requirement | How this project meets it |
|---|---|
| Immersive | First-person view inside a dark room, flashlight, wall collision, ambient and laser sound |
| Interactive | Aim at and rotate mirrors; the laser updates live; the sensor opens the door; walk to the exit |
| Imaginative | Escape-room story: restore power to the lab |
| 3D modelling | Room, door and alcove, pillar, mirrors with stands, laser emitter, sensor, lab props (desk, crates, pipes, control panel, ceiling fan, beacon) |
| Animation + 3D transformations | Mirror rotation (`glRotatef`), sliding door (translation), rotating ceiling fan and warning beacon (nested transformations / object hierarchy), light fade-in, pulsing beam and sensor glow |
| Light source | Flashlight spotlight (`GL_LIGHT0`), room light (`GL_LIGHT1`) switching on, emissive laser beam and sensor |
| Sound (bonus) | Ambient hum, laser hum, mirror click, door slide, success chime (a minimal set of 3 is acceptable) |

### Syllabus links (use in the report and viva)
- **Unit II:** event-driven input (keyboard, mouse, window events).
- **Unit IV:** 3D transformations, viewing pipeline (view and projection matrices), depth buffer (visible surface detection), lighting.
- **Unit V:** geometric modelling, object hierarchies, collision detection, behaviour modelling (game state).

---

## 3. Scope

**In scope**
- First-person camera (WASD + mouse look), wall, pillar and mirror collision.
- **One main level:** 2 rotatable mirrors on fixed stands, 1 pillar, 1 emitter, 1 sensor, 1 door with an exit alcove.
- Laser **reflection only**, in the horizontal XZ plane at constant height.
- Flashlight, dim ambient light, room lights turning on when solved.
- **Lab feel (cheap but makes it look like a finished project):** lab props from primitives (desk with monitor, crates, wall pipes, control panel by the door); a **ceiling fan** (hierarchical model: motor + 4 blades) that spins; a **warning beacon** that spins red and turns green when solved; small glow sparks where the beam hits a mirror; a short emergency-light flicker when the level starts.
- **Title screen** with the story and an **ending screen** ("Power restored. You escaped!").
- Simple HUD (crosshair, hint text, help overlay).
- Sound effects (minimal is fine, see Step 13).
- Unit tests for the laser maths and level solvability.

**Why mirrors are rotate-only (a deliberate decision):** the lab rules require the 3 I's, 3D modelling, animation and 3D transformations, and a light source. Rotating mirrors meets "interactive" and shows 3D transformations; picking up and carrying mirrors would only add collision and placement bugs. The saved time goes into the lab feel above.

**Out of scope (do not build unless the student asks)**
- Picking up or moving mirrors, refraction and prisms, shadows, particle systems, physics engines, model loading, textures, shaders, networking, VR headset support (here "VR" means an immersive first-person 3D experience in OpenGL, not a headset).
- *Optional extension, only after Steps 0 to 16 are finished:* **Level 2** (Section 10), then a moving mirror or a glass block that bends the beam.

---

## 4. Controls

| Input | Action |
|---|---|
| Mouse | Look around |
| W A S D | Move |
| Q / E | Rotate the mirror under the crosshair by 5° per tap (hold to repeat) |
| Left click | Capture the mouse again after Esc |
| F | Toggle flashlight |
| R | Reset current level |
| P | Pause |
| H | Show or hide help overlay |
| F3 | Debug overlay (FPS, position, renderer string, laser info) |
| F4 | Debug drawing (mirror normals, hit points) |
| Esc | Release the mouse; press Esc again to quit; click to capture the mouse again |

---

## 5. Machine setup from zero (Step 0 does this)

The student has **nothing OpenGL-related installed**. Good news: OpenGL itself needs no installation. It comes with the graphics driver and the OS or compiler SDK. What is needed is a **C++ compiler, CMake, Git, Python** and an **up-to-date GPU driver**. GLFW is downloaded automatically by CMake.

### 5.1 Environment doctor (run these first and report a table: tool, found?, version)

Detect the OS first. Then check:

| Tool | Windows (PowerShell) | macOS / Linux |
|---|---|---|
| Git | `git --version` | `git --version` |
| CMake (need 3.20+) | `cmake --version` | `cmake --version` |
| Python 3 | `python --version` | `python3 --version` |
| C++ compiler | see below | `c++ --version` |
| Package manager | `winget --version` | `brew --version` / `apt --version` |
| Internet / GitHub reachable | `git ls-remote https://github.com/glfw/glfw.git HEAD` | same |

### 5.2 Windows (most likely OS)
Build **natively on Windows, not inside WSL** (a WSL build needs extra display setup and is not worth it).

1. **Compiler:** Visual Studio 2022 Build Tools with the **"Desktop development with C++"** workload (this also installs the Windows SDK that provides `GL/gl.h`). Check:
   `& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`
   If nothing is printed, install it (**ask the student first: 3 to 6 GB and needs admin rights**):
   `winget install --id Microsoft.VisualStudio.2022.BuildTools -e --override "--wait --passive --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"`
   Manual fallback: download "Build Tools for Visual Studio 2022" from visualstudio.microsoft.com/downloads, tick "Desktop development with C++", install.
2. **CMake:** `winget install --id Kitware.CMake -e` (manual: cmake.org/download, choose the Windows x64 installer and tick "Add CMake to the system PATH").
3. **Git:** `winget install --id Git.Git -e` (manual: git-scm.com). Then set `git config --global user.name` and `user.email` if they are empty.
4. **Python 3:** `winget install --id Python.Python.3.12 -e` (manual: python.org, tick "Add python.exe to PATH").
5. **After installing anything, PATH changes only apply to new terminals.** Tell the student to close and reopen the terminal (or restart the Claude desktop app) and re-run the doctor.
6. **GPU driver:** if the machine is a laptop with NVIDIA/AMD/Intel graphics, the driver should be reasonably current. The smoke test in Step 1 prints `GL_RENDERER` and `GL_VERSION`. If the renderer says **"GDI Generic"** or the version is **1.1**, the driver is missing or the app is running in a remote session. Tell the student to update or install the GPU driver (Windows Update, or the NVIDIA/AMD/Intel site) and reboot.
7. **No admin rights (for example a college laptop)?** Stop and ask the student. The fallback is portable tools (w64devkit MinGW zip plus the CMake zip) which Claude Code can unpack into a user folder and add to the PATH of the session.

On Windows, only OpenGL **1.1** functions are declared in the system header. That is enough: everything this project uses (`glBegin/glEnd`, matrices, `glLight*`, `glFrustum`, `glBlendFunc`, `glPushAttrib`) is OpenGL 1.0 or 1.1. **Do not use any OpenGL function newer than 1.1** (no `glBlendEquation`, no `GL_CLAMP_TO_EDGE`, no `GL_MULTISAMPLE` token, no shaders, no VBOs).

### 5.3 macOS
`xcode-select --install` (compiler, git, python3), then `brew install cmake` (if Homebrew is missing, tell the student to install it from brew.sh or to install CMake from cmake.org). Define `GL_SILENCE_DEPRECATION`. Do **not** set core-profile or forward-compatible window hints; GLFW then gives a legacy 2.1 context, which is what we want.

### 5.4 Linux (Ubuntu/Debian)
```
sudo apt update
sudo apt install build-essential cmake git python3 mesa-utils \
  libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
  libwayland-dev libxkbcommon-dev wayland-protocols
```
(`sudo` needs the student's password, so ask them to run it.) If the Wayland packages are a problem, set `GLFW_BUILD_WAYLAND OFF` in CMake.

### 5.5 Downloads the project itself needs (done in Step 0/1, need internet)
- GLFW 3.4: fetched by CMake `FetchContent` (needs Git).
- `third_party/miniaudio.h`: `https://raw.githubusercontent.com/mackron/miniaudio/master/miniaudio.h`
- `third_party/stb_easy_font.h`: `https://raw.githubusercontent.com/nothings/stb/master/stb_easy_font.h`
- Use `curl -L -o <file> <url>` (Windows 10/11 and macOS/Linux have `curl`). If that fails, ask the student to open the URL in a browser, save the file into `third_party/`, and tell you.
- Both files carry their own license text at the top or bottom. Read it, record it in `CREDITS.md`.

---

## 6. Tech stack

- **Language/build:** C++17, CMake 3.20+, Git.
- **GLFW 3.4:** window, input, GL context.
- **Fixed-function OpenGL (compatibility profile):** the same style as the lab programs (`glPushMatrix`, `glRotatef`, `glTranslatef`, `glLight*`, `glBegin/glEnd`). **No shaders.**
- **No GLU and no GLM.** Write `perspective()` (via `glFrustum`) and `lookAt()` (via `glMultMatrixf`) ourselves. This shows the viewing pipeline (Unit IV) and removes a dependency.
- **miniaudio** (single header): sound.
- **stb_easy_font** (single header): on-screen text.
- Own tiny `Vec2` / `Vec3` header.
- **Assets:** none to download. Geometry is built from primitives in code. Sounds are generated by `tools/gen_sounds.py` (Python standard library only) into `assets/sounds/*.wav`.

---

## 7. Architecture

```
laser-escape-room/
├── CMakeLists.txt
├── PLAN.md
├── README.md                  # how to build/run, controls
├── CREDITS.md                 # every third-party file or idea, with license
├── docs/
│   ├── PROGRESS.md            # CURRENT STATE: current step, decisions, known issues, one line per finished step
│   ├── VIVA_NOTES.md          # formulas and "how does X work" answers, per module
│   └── REPORT_NOTES.md        # raw material for the report (screenshots to take, results)
├── third_party/               # miniaudio.h, stb_easy_font.h
├── assets/sounds/             # generated WAV files
├── tools/gen_sounds.py
├── src/
│   ├── main.cpp               # window, main loop, wiring
│   ├── core/                  # NO OpenGL in this folder (so it can be unit tested)
│   │   ├── vec.h              # Vec2, Vec3, dot, cross, normalize, helpers
│   │   ├── types.h            # Mirror, Box, Emitter, Sensor, Door, Room, LaserSegment, Level
│   │   ├── levels.h/.cpp      # level data (data-driven)
│   │   ├── laser.h/.cpp       # traceLaser() pure function
│   │   └── collision.h/.cpp   # circle-vs-box, ray-vs-box, ray-vs-mirror (picking)
│   ├── gfx/
│   │   ├── view.h/.cpp        # perspective() via glFrustum, lookAt() via glMultMatrixf
│   │   ├── draw.h/.cpp        # drawBox, drawGridQuad, drawCylinder, drawDisc
│   │   ├── lighting.h/.cpp    # ambient, flashlight, room light
│   │   ├── props.h/.cpp       # room, door, alcove, pillar, mirror+stand, emitter, sensor
│   │   └── laser_render.h/.cpp# billboard beam drawing
│   ├── game/
│   │   ├── camera.h/.cpp      # first-person camera, movement, mouse look
│   │   ├── interaction.h/.cpp # targeting and rotating mirrors
│   │   └── game.h/.cpp        # state machine, level loading, door and win logic
│   ├── audio/audio.h/.cpp     # miniaudio wrapper (the only file that defines MINIAUDIO_IMPLEMENTATION)
│   └── ui/hud.h/.cpp          # crosshair, text, help overlay, debug overlay, win screen
└── tests/
    └── test_laser.cpp         # tests for laser maths and level solvability
```

**CMake layout.** A static library `game_core` built from `src/core/*.cpp` (no OpenGL). The executable `laser_escape` links `game_core`, `glfw` and `OpenGL::GL` (via `find_package(OpenGL REQUIRED)`). The test executable `test_laser` links only `game_core`. Add a post-build step that copies `assets/` next to the executable (`$<TARGET_FILE_DIR:laser_escape>`) and make the code find assets relative to the executable, so sounds load no matter where it is launched from. Set `GLFW_BUILD_DOCS`, `GLFW_BUILD_TESTS`, `GLFW_BUILD_EXAMPLES` to `OFF`. Enable `enable_testing()` and `add_test(...)`. Compiler flags: `/W3 /utf-8` on MSVC, `-Wall -Wextra` elsewhere. On Windows define `NOMINMAX` and `_USE_MATH_DEFINES`, or use your own `constexpr float PI`.

---

## 8. Conventions (keep these identical everywhere)

**World axes.** Right-handed, **Y up**, units are metres, floor at `y = 0`. **−Z is north, +Z is south, +X is east.** The room is x, z ∈ [−5, 5] and 3 m high. Eye height 1.6 m. The laser travels at constant height **y = 1.2**. All laser maths is **2D in the XZ plane**; a 3D point `(x, y, z)` maps to the 2D point `(x, z)`.

**Camera.** `yaw` in radians, 0 means looking north (−Z), increasing yaw turns right (toward +X). `pitch` positive looks up, clamped to ±85°.
```
forward = ( cos(pitch)*sin(yaw),  sin(pitch), -cos(pitch)*cos(yaw) )
right   = ( cos(yaw), 0, sin(yaw) )
walkFwd = ( sin(yaw), 0, -cos(yaw) )        // horizontal, used for WASD
mouse:  yaw += dx*sens;   pitch -= dy*sens  // GLFW's y grows downward
```

**Mirror.** A thin vertical panel, 1.2 m wide, 1.6 m tall, centred at `pos` (y = 1.2 so it spans 0.4 to 2.0 m). It rotates about Y by `yawDeg`, exactly like `glRotatef(yawDeg, 0, 1, 0)`. With θ = yawDeg in radians:
```
tangent (along the mirror surface)  t = ( cosθ, 0, -sinθ )
reflective-face normal              n = ( sinθ, 0,  cosθ )
```
The mirror segment in 2D is `center ± t * width/2`. Only the **front face** (the side `n` points toward) reflects: a beam reflects only if `dot(d, n) < 0`. A beam hitting the back is absorbed. In the drawing code the front face is the **+Z side in local space**.

**Rotation steps.** Q/E change `yawDeg` in steps of **5°** (hold repeats about 12 steps per second). Start angles and solution angles in level data are multiples of 5°, and yaw is kept in (−180°, 180°].

**Core types.**
```cpp
struct Mirror  { Vec3 pos; float yawDeg; float width = 1.2f; float height = 1.6f; };   // fixed on its stand; only yaw changes
struct Box     { Vec3 min, max; };                 // pillars, alcove walls, door panel, etc. (AABB)
struct Emitter { Vec3 pos; Vec3 dir; };            // dir horizontal and normalised
struct Sensor  { Vec3 pos; float radius = 0.4f; bool hit = false; };
struct Door    { Box closedBox; float openAmount = 0.f; bool opening = false; };   // 0 closed .. 1 open
struct Room    { Box bounds; };                    // inside of the room
struct LaserSegment { Vec3 a, b; };

// Pure function (no OpenGL). Resets and sets sensor.hit. Returns the beam polyline.
std::vector<LaserSegment> traceLaser(const Emitter&, const std::vector<Mirror>&,
                                     const std::vector<Box>& obstacles,
                                     const Room&, Sensor&, int maxBounces = 8);
```

---

## 9. The hard parts, in detail

Read the matching subsection before implementing the step. The code is **sketches**: adapt names, but keep the maths.

### 9.1 View and projection (Step 3)
Per frame: `glMatrixMode(GL_PROJECTION); glLoadIdentity(); applyPerspective(...)`, then `glMatrixMode(GL_MODELVIEW); glLoadIdentity(); applyLookAt(...)`. Recompute the aspect ratio from the current framebuffer size every frame (use `glfwGetFramebufferSize`, and call `glViewport` too), so resizing works. Enable `GL_DEPTH_TEST` and clear `GL_DEPTH_BUFFER_BIT` each frame.

```cpp
void applyPerspective(float fovYDeg, float aspect, float zNear, float zFar) {
    float top = zNear * tanf(radians(fovYDeg) * 0.5f);
    float right = top * aspect;
    glFrustum(-right, right, -top, top, zNear, zFar);      // use fov 60, near 0.1, far 50
}
void applyLookAt(Vec3 eye, Vec3 center, Vec3 up) {
    Vec3 f = normalize(center - eye);
    Vec3 s = normalize(cross(f, up));
    Vec3 u = cross(s, f);
    float m[16] = {            // column-major: each row below is one COLUMN
        s.x, u.x, -f.x, 0,
        s.y, u.y, -f.y, 0,
        s.z, u.z, -f.z, 0,
        0,   0,    0,   1 };
    glMultMatrixf(m);
    glTranslatef(-eye.x, -eye.y, -eye.z);
}
```
**Pitfalls:** OpenGL matrices are column-major (the array above is written column by column). If the world looks mirrored or everything is black, check the sign of `f` and the order of the two calls. Near plane 0 breaks the depth buffer. **Check:** the floor must stay under you and turning right must move the scene left.

### 9.2 Collision and movement (Step 5)
The player is a circle (radius 0.3) in XZ. Collision shapes are all 2D boxes: room bounds (inside), pillars, alcove walls, the door panel while closed (or until `openAmount > 0.9`), and each mirror (with its stand) as a 0.8 × 0.8 box around its centre.
```cpp
// Push the circle out of a box. Returns true if they overlapped.
bool resolveCircleBox(Vec2& c, float r, Vec2 bmin, Vec2 bmax) {
    Vec2 q = { clampf(c.x, bmin.x, bmax.x), clampf(c.y, bmin.y, bmax.y) };  // closest point on box
    Vec2 diff = c - q;  float d2 = dot(diff, diff);
    if (d2 >= r*r) return false;
    if (d2 > 1e-8f) { c = q + diff * (r / sqrtf(d2)); }      // push out along the contact normal
    else { /* centre is inside the box: push out along the axis of least penetration */ }
    return true;
}
```
Process: compute the wished new position, run `resolveCircleBox` against every obstacle (a couple of passes are fine), then keep the player inside the room by clamping `x ∈ [min.x + r, max.x − r]` and the same for z. Pushing out along the contact normal gives **wall sliding for free**. **Pitfall:** multiply movement by `dt` and clamp `dt` to 0.05 s, otherwise a lag spike lets the player jump through a wall. **Check:** walk diagonally into a wall; you should slide along it. Walk into the pillar corner; you should not stick.

### 9.3 Lighting with the fixed-function pipeline (Step 6)
Setup once: `glEnable(GL_LIGHTING)`, `glEnable(GL_NORMALIZE)`, `glEnable(GL_COLOR_MATERIAL)`, `glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE)`, and a very dim global ambient: `glLightModelfv(GL_LIGHT_MODEL_AMBIENT, {0.05, 0.06, 0.09, 1})`.

Flashlight, **every frame, right after `applyLookAt`** (light positions and directions are transformed by the modelview matrix that is current when you call `glLightfv`; set them before that matrix changes, and **not** inside a `glPushMatrix` that moves things):
```cpp
GLfloat pos[4] = { eye.x, eye.y, eye.z, 1.0f };                // w = 1: positional light
GLfloat dir[3] = { fwd.x, fwd.y, fwd.z };
glLightfv(GL_LIGHT0, GL_POSITION, pos);
glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, dir);
glLightf (GL_LIGHT0, GL_SPOT_CUTOFF, 22.0f);                   // half-angle of the cone, degrees
glLightf (GL_LIGHT0, GL_SPOT_EXPONENT, 12.0f);                 // higher = tighter bright centre
glLightf (GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
glLightf (GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.05f);
glLightf (GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.02f);
// diffuse colour warm white (1, 0.95, 0.8). Toggle with F: glEnable/glDisable(GL_LIGHT0)
```
Room light `GL_LIGHT1`: a positional white light at the ceiling centre `(0, 2.8, 0, 1)`, off at first. On success its diffuse and ambient intensity go from 0 to 1 over about 2 seconds (`intensity = smoothstep`).

**Pitfalls (all very common):**
- **Per-vertex lighting:** a big wall made of 2 triangles gets lit only at its 4 corners, so the flashlight cone is invisible. Build floor, ceiling and walls with `drawGridQuad(..., 20, 20)` or finer so vertices are about 0.5 m apart.
- **Normals:** every vertex needs `glNormal3f`. Wall normals point **into the room**, the floor is `+Y`, the ceiling is `−Y`. Wrong normals give a black or flat-looking scene.
- Leave **face culling off** until everything looks right. Then it is optional.
- **Emissive things** (beam, sensor glow, emitter lens, HUD): `glDisable(GL_LIGHTING)` and draw with `glColor`. Always restore state afterwards. The simplest safe way is `glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)` ... `glPopAttrib()` around such blocks.
- Use **at most 2 lights**. It is fast and enough.
**Check:** in the dark room only the flashlight circle is bright, it follows the view, it has a smooth edge, and F turns it off.

### 9.4 Laser tracing (Step 2): the riskiest piece, do it first
It is a pure function in `src/core/laser.cpp` with **no OpenGL**, so it is unit-tested before any graphics exist.

Helpers in 2D (use `Vec2 = (x, z)`):
```cpp
static float cross2(Vec2 a, Vec2 b) { return a.x*b.y - a.y*b.x; }

// Ray P + t*d against segment A..B. Derivation: P + t d = A + u e with e = B-A; cross both sides with e and with d.
bool raySegment(Vec2 P, Vec2 d, Vec2 A, Vec2 B, float& t) {
    Vec2 e = B - A;
    float denom = cross2(d, e);
    if (fabsf(denom) < 1e-6f) return false;                 // parallel
    Vec2 AP = A - P;
    t = cross2(AP, e) / denom;
    float u = cross2(AP, d) / denom;
    return t > 1e-4f && u >= 0.f && u <= 1.f;
}

// Ray against a 2D box using the slab method. Gives entry and exit distances.
bool raySlab2D(Vec2 P, Vec2 d, Vec2 bmin, Vec2 bmax, float& tEnter, float& tExit) {
    float t0 = -INFINITY, t1 = INFINITY;
    for (int a = 0; a < 2; ++a) {
        float p = a==0 ? P.x : P.y, dd = a==0 ? d.x : d.y;
        float lo = a==0 ? bmin.x : bmin.y, hi = a==0 ? bmax.x : bmax.y;
        if (fabsf(dd) < 1e-8f) { if (p < lo || p > hi) return false; }   // parallel to this slab
        else {
            float ta = (lo - p) / dd, tb = (hi - p) / dd;
            if (ta > tb) std::swap(ta, tb);
            t0 = std::max(t0, ta);  t1 = std::min(t1, tb);
            if (t0 > t1) return false;
        }
    }
    tEnter = t0; tExit = t1; return true;
}

// Ray against a circle (d must be unit length). First hit distance.
bool rayCircle(Vec2 P, Vec2 d, Vec2 C, float r, float& t) {
    Vec2 m = P - C;  float b = dot(m, d);  float c = dot(m, m) - r*r;
    float disc = b*b - c;  if (disc < 0) return false;
    float s = sqrtf(disc);  t = -b - s;  if (t < 1e-4f) t = -b + s;
    return t > 1e-4f;
}
```
Main loop (follow exactly):
```
sensor.hit = false
P = emitter.pos (as 2D, plus small offset along dir); d = normalize(emitter.dir); ignore = -1
for bounce = 0 .. maxBounces:
    best = +inf; kind = None
    for each mirror i != ignore:     // ignore = the mirror we just reflected from, avoids re-hitting it at t≈0
        A,B = center ∓ t*width/2 (2D);  if raySegment(P,d,A,B,t) and t < best → best=t, kind=Mirror, idx=i
    for each obstacle box:           // blocks entered from outside
        if raySlab2D(...) and tEnter > 1e-4 and tEnter < best → best=tEnter, kind=Block
    room walls: raySlab2D(P,d,room.min,room.max) → tExit (always exists from inside); if tExit < best → best=tExit, kind=Wall
    sensor: if rayCircle(...) and t < best → best=t, kind=Sensor
    push LaserSegment{ P3D(y = emitter.pos.y), (P + d*best)3D }
    if kind == Mirror:
         n = (sinθ, cosθ) as 2D normal
         if dot(d,n) < 0:  d = d - 2*dot(d,n)*n ;  P = P + d_old*best ;  ignore = idx ; continue
         else stop                                  // back of the mirror: absorbed
    if kind == Sensor: sensor.hit = true; stop
    otherwise stop                                  // Block or Wall
```
Pitfalls: (1) forgetting `ignore` makes the beam re-hit the mirror it just left. (2) The closed **door panel and alcove walls are obstacles** too (pass them in). (3) Reflection formula is `r = d − 2(d·n)n` with a **unit** `n`. (4) Keep `sensor.hit` reset at the start of every call.

**Hand-checked example (use it as test 1):** beam `d = (1,0,0)` hitting a mirror whose `n = (−1,0,1)/√2` (that is `yawDeg = −45°`) reflects to `(0,0,1)`. Check: `d·n = −0.7071`, `r = d − 2(−0.7071)n = (1,0,0) + 1.4142·(−0.7071, 0, 0.7071) = (0,0,1)` ✓.

**Tests** (`tests/test_laser.cpp`). **Do not use plain `assert()`**: it is compiled out in Release builds. Write a tiny `CHECK(cond)` macro that always runs and returns a non-zero exit code on failure. Tests:
1. `yaw = −45°` turns +X into +Z (the example above).
2. Hitting the back of a mirror stops the beam (one segment, no reflection).
3. The beam stops at a room wall (segment end on the wall).
4. An obstacle between the emitter and the mirror blocks the beam.
5. The beam reaching the sensor sets `sensor.hit = true`, and a missed beam leaves it false.
6. Two mirrors in a chain give 3 segments and the correct final direction.
7. The bounce cap stops two facing mirrors from looping forever.
8. For **every level**: the stored solution yaws make `sensor.hit == true` and the **start yaws do not** (a level that starts solved is a bug).

### 9.5 Drawing the beam (Step 8)
Do not use `GL_LINES` with a big `glLineWidth` (unreliable in legacy GL). Draw each segment as a **camera-facing quad** (billboard):
```cpp
Vec3 mid = (a + b) * 0.5f;
Vec3 dir = normalize(b - a);
Vec3 toCam = normalize(eye - mid);
Vec3 side = cross(dir, toCam);
side = (length(side) < 1e-3f) ? Vec3{0,1,0} : normalize(side);   // looking straight along the beam
// quad corners: a+side*w, a-side*w, b-side*w, b+side*w     (w = half width)
```
State and order: draw **after all opaque geometry**. `glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);` (depth **test** stays on so walls hide the beam, depth **writes** off so beam quads don't hide each other). Two passes per segment: a wide faint glow (`w = 0.06`, alpha about 0.25) then a thin bright core (`w = 0.012`, alpha 1, colour (1, 0.25, 0.25)). Pulse the alpha lightly with `0.85 + 0.15*sin(time*8)`. Add a small glow quad at each mirror hit and at the sensor. Restore state with `glPopAttrib()`. **Check:** the beam is visible, thin and bright from every angle, and it is hidden behind the pillar when the pillar is in front of it.

### 9.6 Mirror targeting and rotation (Step 9)
**Targeting.** Cast the ray `eye + t*forward` against each mirror. Easiest exact method: transform the ray into the mirror's local frame, then do a 3D slab test against a slightly thick box.
```cpp
bool rayMirror(Vec3 eye, Vec3 dir, const Mirror& m, float& tHit) {
    float th = radians(m.yawDeg);
    Vec3 tx = { cosf(th), 0, -sinf(th) }, nz = { sinf(th), 0, cosf(th) };   // local x and z axes
    Vec3 o = eye - m.pos;
    Vec3 lo = { dot(o, tx),  o.y, dot(o, nz) };      // ray origin in local space
    Vec3 ld = { dot(dir, tx), dir.y, dot(dir, nz) }; // ray direction in local space
    Vec3 half = { m.width*0.5f, m.height*0.5f, 0.15f };   // 0.15 thick makes aiming easier
    // 3D slab test of (lo, ld) against [-half, +half]; return entry distance in tHit
}
```
Target the **nearest** hit within **3 m**. Draw the targeted mirror with a bright outline or tint, and turn the crosshair a different colour.

**Interaction (rotate only; mirrors stay on their stands).** Each frame, find the targeted mirror (the nearest hit within 3 m, or none). While one is targeted, Q/E rotate it by 5° per tap, repeating about 12 times per second while held (see Section 8). The new yaw is applied **immediately** and is the same yaw used by `traceLaser` and by the drawing code, so the beam always matches what you see. Play the click sound on each step. **R** restores the start yaws. Use key callbacks for one-shot keys.
**Fairness:** with a sensor radius of 0.4 and 5° steps the puzzle is solvable without pixel-hunting. If it feels fiddly, increase the sensor radius a little rather than adding snapping logic.

### 9.7 Door, light-up and level flow (Step 11)
State machine: `Title → Playing → Solved (latched) → DoorOpening → DoorOpen → LevelComplete (ending screen)`. `sensor.hit` **latches**: once true it stays solved even if the mirror is moved later. On solve: chime, `door.opening = true`, start the room-light fade. `openAmount` goes 0 to 1 over 2 s using `smoothstep`; draw the door slid up (translate along Y by `openAmount * doorHeight`) and remove the door box from collision when `openAmount > 0.9`. **Exit alcove:** a small enclosed area behind the door made of two thin side walls plus the door panel, all inside the room bounds. When the player's centre enters the **exit zone box** inside the alcove, load the next level (or show the win screen after the last level).

### 9.8 Text and HUD (Step 14)
Draw the HUD **last** with an orthographic projection (`glOrtho(0, w, h, 0, -1, 1)` so y grows downward), lighting and depth test disabled, then restore.
```cpp
char buf[99999];
int quads = stb_easy_font_print(x, y, (char*)text, nullptr, buf, sizeof(buf));
glEnableClientState(GL_VERTEX_ARRAY);
glVertexPointer(2, GL_FLOAT, 16, buf);
glDrawArrays(GL_QUADS, 0, quads * 4);
glDisableClientState(GL_VERTEX_ARRAY);
```
`stb_easy_font` text is small (about 7 px). Wrap it in `glPushMatrix(); glScalef(2,2,1); ... glPopMatrix();` for readability. Set colour with `glColor3f` before drawing. The crosshair is two short `GL_LINES`.

### 9.9 Audio (Step 13)
Use miniaudio's high-level engine. `#define MINIAUDIO_IMPLEMENTATION` in **exactly one** `.cpp` (`audio.cpp`), and define `NOMINMAX` before including it on Windows. Linux needs `-ldl -lpthread -lm` (link `${CMAKE_DL_LIBS}` and `Threads::Threads`).
```cpp
static ma_engine g_engine;  static bool g_ok = false;
void audioInit()  { g_ok = (ma_engine_init(nullptr, &g_engine) == MA_SUCCESS); }   // false → silently run without sound
void playSfx(const std::string& path) { if (g_ok) ma_engine_play_sound(&g_engine, path.c_str(), nullptr); }
// loops: keep an ma_sound per loop
ma_sound_init_from_file(&g_engine, path.c_str(), 0, nullptr, nullptr, &snd);
ma_sound_set_looping(&snd, MA_TRUE);  ma_sound_start(&snd);   // ma_sound_stop(&snd) to stop
```
Laser hum loop plays while the level is active; ambient loop always; one-shots for mirror click, door slide, chime. **The game must run fine if audio fails to initialise.** Paths are resolved relative to the executable (see Section 7). Compiling miniaudio is slow, so keep it in its own `.cpp`.

`tools/gen_sounds.py` (standard library only: `wave`, `struct`, `math`, `random`), 22,050 Hz, mono, 16-bit. Make loops **seamless** by using whole numbers of cycles in the loop length.
- `ambient.wav` (4 s): low hum, 55 Hz + 110 Hz sines, quiet.
- `laser_hum.wav` (2 s): 220 Hz + 330 Hz with slight amplitude wobble.
- `mirror_click.wav` (0.05 s): noise burst with fast exponential decay.
- `door_slide.wav` (1.8 s): noise with a fade-in and fade-out.
- `success_chime.wav` (1.2 s): C5, E5, G5 arpeggio with decay.

### 9.10 Window, input and main loop (Steps 1 and 4)
Create the window with GLFW **default hints only** (no core profile). `glfwSwapInterval(1)` for vsync. Request 4× MSAA with `glfwWindowHint(GLFW_SAMPLES, 4)` (do not call `glEnable(GL_MULTISAMPLE)`; the token is newer than GL 1.1 on Windows and it is on by default). Mouse look: `glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED)`, a cursor-position callback with **the first event ignored** (to avoid a jump), and `GLFW_RAW_MOUSE_MOTION` if `glfwRawMouseMotionSupported()`. Esc releases the cursor (`GLFW_CURSOR_NORMAL`); a click captures it again; Esc again quits. Keys: poll movement keys with `glfwGetKey` each frame; use callbacks for one-shot keys (F, R, P, H, F3, F4) and mouse clicks. Delta time from `glfwGetTime()`, clamped to 0.05. Print `glGetString(GL_VERSION)` and `GL_RENDERER` at startup.

---

## 10. Levels (data-driven, in `core/levels.cpp`)

Each level holds: player spawn and yaw, emitter, sensor, mirrors (position, **start yaw**, **solution yaw**), obstacle boxes (pillars, alcove walls), door, exit zone, hint text. Adding a level is only adding data. These suggestions have been hand-verified with the reflection formula; **the unit test is the final judge**, and values may be tuned.

**Level 1 (the core level): "Backup line"** (pillar and two mirrors)
- Emitter on the west wall at `(−4.9, 1.2, 3)`, `dir = (1,0,0)`.
- Pillar box x ∈ [−0.5, 0.5], z ∈ [2.5, 3.5] blocks the straight path.
- Mirror A at `(−2.5, 1.2, 3)`, start yaw `30°`, **solution yaw `−135°`** (turns +X into −Z).
- Mirror B at `(−2.5, 1.2, −3)`, start yaw `−30°`, **solution yaw `45°`** (turns −Z into +X).
- Sensor on the east wall at `(4.9, 1.2, −3)`, radius 0.4.
- Alcove on the south wall: door panel at z ∈ [4.0, 4.1], x ∈ [−1, 1]; thin side walls at x = ±1 for z ∈ [4.0, 5.0]; exit zone x ∈ [−0.6, 0.6], z ∈ [4.3, 4.9].
- Spawn near `(2, 1.6, 0)` looking west (yaw −90°). Hint: "The pillar blocks the laser. Aim at a mirror and rotate it (Q / E) to send the beam around the pillar."
- Lab props go in the free areas (for example a desk near the north-east, crates along the south-west, pipes on the walls, a control panel next to the exit door), **never on the beam path** (the beam runs along z = 3 from the west wall to the pillar, along x = −2.5 between the mirrors, and along z = −3 to the east wall).
- The designed solution is the only one the test checks; other mirror angles that also reach the sensor are fine.

**Level 2 (optional extension, only after Step 16 is done):** reuse the same room with a third mirror and a second pillar (or a mirror whose start angle is far from its solution). Design it together with the student, add it as data in `levels.cpp`, and the solvability test (test 8 in Section 9.4) must pass. Nothing else in the code should need to change.

---

## 11. Implementation steps (one person, risk first)

Steps are grouped into **tracks** (labels in brackets): **S** setup, **L** laser and interaction, **W** world and engine, **G** game and feel, **D** documentation. The order puts the riskiest, graphics-free work (laser maths) early. Hours are rough, per step, including testing. **Total about 60 to 85 hours.**

### PHASE 1 (target: room, flashlight, models, one working mirror and laser)

| # | Track | Step | Hours |
|---|---|---|---|
| 0 | S | Environment doctor and installs | 1–3 |
| 1 | S | Skeleton and smoke test | 2–3 |
| 2 | L | Laser tracing and tests | 6–8 |
| 3 | W | Math, view and drawing helpers | 3–4 |
| 4 | W | First-person camera and input | 3–4 |
| 5 | W | Room and collision | 4–5 |
| 6 | W | Lighting | 3–4 |
| 7 | W | Props, models and lab dressing | 6–8 |
| 8 | L | Laser rendering | 3–4 |
| 9 | L | Mirror targeting and rotation | 3–4 |
| 10 | S | Phase 1 integration and demo | 2–3 |

**Step 0: Environment doctor and installs** (S)
- Run Section 5. Report the table. Install what is missing using the install policy. Re-run until everything is green.
- **Acceptance:** `git`, `cmake` (3.20+), `python`, and a C++ compiler all report versions from a **fresh terminal**, and GitHub is reachable.

**Step 1: Skeleton and smoke test** (S)
- Create the folder layout, `CMakeLists.txt` (Section 7), `.gitignore` (ignore `build/`), `README.md`, `CREDITS.md`, `docs/PROGRESS.md`, then `git init` and a first commit. Download the two single headers (Section 5.5).
- `main.cpp`: open a window, print `GL_VERSION` and `GL_RENDERER`, draw a **spinning coloured triangle** with `glRotatef` and `glBegin(GL_TRIANGLES)`, quit on Esc.
- Build commands: `cmake -S . -B build` then `cmake --build build --config Release`. Run the executable from `build/Release` (Windows multi-config) or `build`.
- **Acceptance:** a window opens with a spinning triangle, the renderer is a real GPU (not "GDI Generic"), and the build works from a clean clone. If the toolchain fails, fix it here, before any game code.
- **Optional private backup:** suggest pushing to a **private** GitHub repo or copying the folder to cloud storage.

**Step 2: Laser tracing and tests** (L)
- Implement `vec.h`, `types.h`, `laser.cpp`, `collision.cpp` (ray helpers), `levels.cpp` (levels from Section 10), and `tests/test_laser.cpp` exactly as in Section 9.4. **No OpenGL in this step.**
- **Acceptance:** `ctest --test-dir build -C Release --output-on-failure` passes all 8 tests, including "every level is solvable and does not start solved".

**Step 3: Math, view and drawing helpers** (W)
- `view.cpp` (Section 9.1) and `draw.cpp`: `drawBox`, `drawGridQuad(w, h, nx, nz, normal)`, `drawCylinder`, `drawDisc`, all with correct normals.
- **Acceptance:** a test scene with a lit cube and cylinder, correct depth ordering, and correct behaviour when the window is resized.

**Step 4: First-person camera and input** (W)
- `camera.cpp` with the conventions in Section 8 and the input details in Section 9.10.
- **Acceptance:** you can look and walk smoothly around a floor, with no flipping at the vertical limits, and turning right turns toward the right.

**Step 5: Room and collision** (W)
- Tessellated floor, ceiling, 4 walls, a pillar, the alcove walls and door panel of Level 1 (`draw` + `props`). Collision as in Section 9.2.
- **Acceptance:** you cannot leave the room or enter the pillar, and you slide along walls instead of sticking.

**Step 6: Lighting** (W)
- Section 9.3: dim ambient, flashlight with F toggle, `GL_LIGHT1` room light (off for now) with a fade function.
- **Acceptance:** the room is nearly dark, the flashlight cone follows the view, with a smooth edge on floor and walls.

**Step 7: Props and models** (W)
- In `props.cpp`: mirror with frame and stand (using the local-space convention in Section 8), emitter box with a glowing red lens, sensor disc with a glowing ring (green, brighter when hit), door panel, pillar. Dark metal room, red emitter, green sensor.
- **Lab dressing** from primitives (keep each prop simple, a few boxes or cylinders): a desk with a monitor, a few crates, wall pipes (cylinders), a control panel next to the door, a **ceiling fan** (hierarchy: motor + 4 blades, built with nested `glPushMatrix`/`glRotatef`, spinning later in Step 12) and a **warning beacon** (small cylinder with an emissive dome). Place props away from the beam path (Section 10).
- **Acceptance:** all Level 1 props appear in the right places (compare with the level data), and look good in the flashlight beam.

**Step 8: Laser rendering** (L)
- `laser_render.cpp` per Section 9.5, fed by `traceLaser` every frame. Emitter lens glow, sensor glow when hit. Add the F3 debug overlay and F4 debug drawing (mirror normals, hit points).
- **Acceptance:** a red beam leaves the emitter, bounces off the mirror and ends at a wall or the sensor; it matches the F4 debug drawing.

**Step 9: Mirror targeting and rotation** (L)
- Section 9.6: crosshair targeting with an outline on the mirror, Q/E rotation in 5° steps.
- **Acceptance:** rotating a mirror moves the beam live; the beam is blocked by the pillar; you can get the beam to the sensor by hand using both mirrors.

**Step 10: Phase 1 integration and demo** (S)
- Play Level 1 end to end by hand, fix integration bugs, record a short screen video as a backup, tag the commit `phase1`.
- **Phase 1 presentation material to prepare:** screenshots of room, props, flashlight and beam; the architecture diagram; the laser algorithm flowchart (Section 9.4); the 3 I's mapping slide.
- **Acceptance (Phase 1 demo):** walk in the dark room with the flashlight, aim at and rotate the mirrors, and see the laser reach the sensor.

### PHASE 2 (target: complete game, polish, report)

| # | Track | Step | Hours |
|---|---|---|---|
| 11 | G | Game state, level flow and screens | 4–5 |
| 12 | G | Animation, effects and lab life | 5–6 |
| 13 | G | Audio | 3–4 |
| 14 | G | HUD, title and ending screens | 4–5 |
| 15 | S | Polish and testing | 4–6 |
| 16 | D | Documentation and submission | 6–8 |

**Step 11: Game state, levels and win flow** (G)
- Section 9.7: state machine (title, playing, solved, door opening, ending), sensor to door trigger, exit alcove, R reset, P pause, restart. Keep level loading data-driven so the optional Level 2 can be added later without code changes.
- **Acceptance:** Level 1 can be completed start to finish; R resets correctly; pausing freezes the world; restart works; no crash; `ctest` still passes.

**Step 12: Animation and effects** (G)
- Door slide with easing, room-light fade-in, pulsing beam and sensor glow.
- **Lab life:** the ceiling fan spins (blades rotate about the motor axis), the beacon spins red and turns green when solved, small additive glow sparks at each mirror hit, and a short emergency-light flicker (the flashlight or room ambient dips for a moment) when the level starts.
- **Acceptance:** the fan and beacon spin continuously; solving the level produces a clear sequence: sensor glows, beacon turns green, door slides open, room lights up.

**Step 13: Audio** (G)
- `tools/gen_sounds.py` and `audio.cpp` per Section 9.9; hook sounds to events. **Minimal version is acceptable if time is short:** only `ambient`, `mirror_click` and `success_chime` (about 2 hours). Add the rest afterwards if there is time.
- **Acceptance:** all sounds play at the right moments, loops never stack, and the game still runs when no audio device exists.

**Step 14: HUD and UX** (G)
- Section 9.8: crosshair (changes colour on a targeted mirror), hint text, help overlay (H), pause screen.
- **Title screen** (game name, one-paragraph story, "Click to start") shown before play, and the **ending screen** ("Power restored. You escaped!", press a key to restart).
- **Application layer (about 1 hour):** (a) a **physics readout** that appears while a mirror is targeted and the beam is hitting it: "Angle of incidence = X°, angle of reflection = X°", where `incidence = acos(−dot(d, n))` using the beam direction `d` and the mirror normal `n` from the laser trace (store the hit info in the trace result); (b) the title screen says it is an optics trainer, and the ending screen shows one line on real-world uses ("The same principle is used in periscopes, laser alarms and optical communication"); (c) the H help overlay has a short "Law of reflection" explanation.
- **Acceptance:** someone who has never seen the game can finish Level 1 from the on-screen hints alone.

**Step 15: Polish and testing** (S)
- Play-test everything, fix bugs, check frame rate, resize and fullscreen behaviour, run `ctest`, test a **clean clone build** (`git clone` into a new folder and build).
- Optional extension only if time remains: Level 2 (Section 10), then a moving mirror or a glass block that bends the beam.
- **Acceptance:** 3 full play-throughs with no crash; the clean clone builds and runs.

**Step 16: Documentation and submission** (D)
- `README.md`, `docs/VIVA_NOTES.md` (Section 14), project report (outline in Section 15), PPT, poster, demo video, final `CREDITS.md`, tag `final`.
- **Acceptance:** the student can explain every module without looking at the code.

---

## 12. Suggested schedule (fill in the dates)

| Block | Steps | Target date |
|---|---|---|
| Setup and risk first | 0, 1, 2 | `____` |
| World and engine | 3, 4, 5, 6, 7 | `____` |
| Laser and interaction | 8, 9, 10 (**Phase 1 evaluation**) | `____` |
| Game and feel | 11, 12, 13, 14 | `____` |
| Polish and docs (**Phase 2 / final**) | 15, 16 | `____` |

Keep about **20% of the time as buffer** and start the documentation notes early (Claude Code keeps `docs/*` updated as it goes). If time runs short, cut in this order: optional extensions (Level 2), audio beyond the minimal 3 sounds, lab-dressing extras. **Never cut Phase 1 features.**

---

## 13. Testing, debugging and the stuck protocol

**Always-available debug aids** (add them early):
- **F3 overlay:** FPS, player position and yaw/pitch, `GL_RENDERER`, number of laser segments, targeted mirror index, `sensor.hit`.
- **F4 debug drawing:** each mirror's normal as a short line, small markers at every laser hit point, the collision boxes as wireframes.
- **Console logs** for state changes (mirror 0 rotated to 45°, sensor hit, door opening, level loaded).

**Stuck protocol (if a step fails twice):**
1. Say exactly what was expected and what happens instead. Do not guess blindly.
2. Isolate: reproduce in the smallest possible case (a unit test for logic problems, a single hard-coded object for visual problems).
3. Add debug output or drawing for the suspected value (a normal, a hit point, a matrix, a light position).
4. Ask the student for the console output or a screenshot and wait.
5. Fix the cause. **Do not rewrite working modules** to get around a bug.

**Common symptoms and likely causes**

| Symptom | Likely cause |
|---|---|
| Black screen | Wrong matrix order/sign, near plane 0, camera inside a box, lighting on with missing normals |
| Scene looks inside-out or mirrored | `lookAt` sign error, face culling on with wrong winding |
| Flashlight does not follow the camera | Light position set before `applyLookAt`, or inside a pushed matrix |
| Flashlight cone looks blocky | Walls not subdivided (Section 9.3) |
| Beam goes the wrong way | Mirror normal vs tangent swapped, or `yawDeg` sign (re-check Section 8) |
| Beam sticks to the mirror it just hit | `ignore` index missing in the trace loop |
| Beam never hits the sensor | Sensor circle too small or not at beam height; sensor not in the trace |
| Beam is a thin invisible line from some angles | Billboard side vector degenerate (use the fallback), depth writes on |
| Player jumps through walls | `dt` not clamped, moving too far per frame |
| Mirror cannot be selected | Ray picking uses world axes instead of local mirror axes |
| Tests pass in Debug but fail or vanish in Release | `assert` used instead of the always-on `CHECK` macro |
| No sound | `ma_engine_init` failed (game must still run), assets not copied next to the exe |
| Crash at startup on Windows | Using a GL function newer than 1.1, or a missing GPU driver |

---

## 14. Viva preparation (Claude Code maintains `docs/VIVA_NOTES.md` as it builds)

After finishing each step, add 3 to 5 lines to `docs/VIVA_NOTES.md` explaining what was built and why, and **ask the student two short viva-style questions** about it (give the answer after they reply). The student must be able to explain, in their own words:
- The frame pipeline: clear, projection (`glFrustum`), view (`lookAt`), lights, opaque objects, beam (blended), HUD.
- Why the view matrix is the inverse of the camera transform, and why the depth buffer is needed.
- Fixed-function lighting: ambient, diffuse, spot cutoff and exponent, attenuation, and why walls are subdivided (per-vertex lighting).
- Mirror transformations: `glPushMatrix`, `glTranslatef`, `glRotatef`, `glPopMatrix`, and why order matters.
- The reflection formula `r = d − 2(d·n)n` and the ray-segment intersection.
- Ray-vs-box (slab) and picking in the mirror's local space; circle-vs-box collision and sliding.
- The game state machine (playing, solved, door opening, level complete) and the door animation easing.
- Why the beam is a billboard with additive blending.
- Which parts are ours and which come from libraries (GLFW, miniaudio, stb_easy_font).

---

## 15. Deliverables

- **Source repo** that builds from a clean clone, with README and CREDITS.
- **Phase 1 and Phase 2 presentations.** Suggested slides: title, introduction and problem, objectives, existing systems, methodology and architecture, tools, the 3 I's mapping, 3D modelling, animation and transformations, lighting, sound, laser algorithm flowchart, syllabus/CO mapping, work completed, challenges, plan for Phase 2, conclusion, references.
- **Project report.** Suggested outline: abstract, introduction, objectives, literature survey, system design (architecture, modules, algorithms), implementation (per module with screenshots), testing and results, conclusion and future work, references.
- **Poster** (for the exhibition) and a **demo video** as backup.

---

## 16. Working rules for Claude Code

1. One step at a time. Never start the next step before the student confirms the acceptance line.
2. Keep every file small and focused. Comment the maths (formulas, why a sign is what it is). No premature abstraction, no template metaprogramming.
3. Do not copy code from other repositories. If you use an idea or snippet from a tutorial or library, note it in `CREDITS.md`. Only use the libraries in Section 6.
4. Never fabricate results. If something does not build or work, say exactly what failed and what you tried.
5. Keep the `main` branch always building. Commit after each step (for example `step 2: laser tracing + tests`). Tag `phase1` and `final`.
6. When a decision is genuinely the student's (art style, difficulty, deadlines), ask. Otherwise pick a sensible default and mention it.
7. Update `docs/PROGRESS.md`, `docs/VIVA_NOTES.md` and `docs/REPORT_NOTES.md` as you go.
8. Prefer asking the student to run something and report back over assuming that a visual result is correct.

---

## 17. Risks and fallbacks

| Risk | Fallback |
|---|---|
| Toolchain install problems (no admin rights, slow download) | Portable MinGW/CMake (Section 5.2), or ask the student to install manually from the links |
| GLFW or CMake trouble on the machine | Use freeglut instead of GLFW (the syllabus uses GLUT); only `main.cpp` and the input code change |
| Flashlight looks blocky | Increase grid tessellation, reduce spot exponent |
| Beam maths bugs | F4 debug drawing, plus the unit tests |
| Level 2 too hard or unfair | Reduce to a single bounce with an obstacle; keep a hint on screen; widen the sensor radius |
| Audio library problems | Ship without sound; the audio module's interface stays so it can be added later |
| Running short of time | Cut the stretch goals, then audio polish, then Level 2 polish; never Phase 1 features |

---

## 18. Fill in before starting

- Student name and USN: `____`
- Guide / professor: `____`
- Phase 1 evaluation date: `____`  | Phase 2 / final date: `____`
- OS and GPU (for example Windows 11, NVIDIA): `____`
- Do you have admin rights on this machine? `____`
- Git remote (optional, private): `____`

**To start:** open this folder in Claude Code and say: *"Read PLAN.md fully. I am working alone on a fresh machine. Begin with Step 0."*
