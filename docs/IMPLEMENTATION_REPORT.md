# Implementation report: Laser Escape Room

**Status of this document:** the build is feature complete (Steps 0 to 15 and Level 2). Sections 1 to 15 describe Phase 1 (tag `phase1`) as it was when written; where something changed later, the note in section 19 ("Final status") says so. Section 16 logs Steps 11 to 14, section 17 logs Level 2 (L2-1 to L2-5), section 18 logs Step 15, and section 19 gives the final state, test summary and what is still to do. Level 2 is documented in section 17.
**Course:** CS373IA Computer Graphics and Virtual Reality, Semester VII, Lab mini project.
**Project:** Laser Escape Room, an immersive first-person 3D optics puzzle in OpenGL (C++).

---

## 1. Project summary

The player stands inside a dark 3D laboratory with a flashlight. A laser emitter is fixed on the west wall and a sensor on the east wall. A pillar in the middle blocks the straight path. Two mirrors stand on fixed stands; the player aims at a mirror and turns it in 5 degree steps, so the beam bounces around the pillar into the sensor. In the finished game, hitting the sensor opens a door, switches the room lights on and lets the player walk out.

**Story line:** *"The lab's power has failed. Redirect the emergency laser to the sensor to restore power and unlock the exit."*

**Application (course outcome CO4):** the game is an interactive optics trainer for school students. Students find optics abstract; here they learn the law of reflection (angle of incidence = angle of reflection) by doing it. The same principle is used in periscopes, laser security alarms, solar mirror concentrators and optical or laser communication.

**Physics model (deliberately simple):** mirror reflection only, in a flat horizontal plane at constant beam height (y = 1.2 m). No refraction, no shadows, no particles.

## 2. Requirements and how they are met

| Mandatory feature (lab rules) | How it is met | Status |
|---|---|---|
| Immersive | First-person view in a dark room, flashlight, walls and objects that block the player, lab props | Done |
| Interactive | Aim at a mirror, turn it with Q / E, the laser updates live, the sensor reacts | Done |
| Imaginative | Escape-room story and an optics-trainer purpose | Done: title, level select, ending screens |
| Modelling of 3D objects | Room, pillar, mirrors, emitter, sensor, door and alcove, desk with monitor, crates, pipes, control panel, ceiling fan, warning beacon, all built in code from primitives | Done |
| Animation and 3D transformations | Mirror rotation, spinning ceiling fan and beacon (nested transformations), pulsing beam, sensor glow, room-light fade; door slide planned | Mostly done |
| A light source | Flashlight spotlight, ceiling room light, emissive beam, sensor ring, lens, monitor, beacon | Done |
| Sound (optional) | Nine generated sounds played with miniaudio | Done |

**Team note:** the rule says teams of 2; this project is built by one student, and the scope was sized for one person.

## 3. Development environment and tools

| Item | Value |
|---|---|
| OS | Windows 11 (build and run natively, not in WSL) |
| GPU | Intel UHD Graphics (OpenGL 4.6 compatibility context). The laptop also has an NVIDIA GTX 1650, which does not work on this machine, so the game runs on the Intel GPU |
| Compiler | Microsoft Visual C++ (Visual Studio 2026 Build Tools, MSVC 19.51), C++17 |
| Build | CMake 4.3.3 (minimum required 3.20), Visual Studio generator |
| Version control | Git 2.49 |
| Python | 3.11.9 (reserved for the Phase 2 sound generator script) |
| Windowing and input | GLFW 3.4, downloaded automatically by CMake (`FetchContent`) |
| Graphics | OpenGL fixed-function pipeline (compatibility profile), no shaders, no GLU, no GLM |
| Text | stb_easy_font 1.2 (single header, public domain / MIT) |
| Sound (Phase 2) | miniaudio 0.11.26 (single header, public domain / MIT-0) |

**Why fixed-function OpenGL:** it is the style used in the course labs (`glBegin`, `glRotatef`, `glLight`), it keeps every line explainable in the viva, and it needs no shader code. Only OpenGL 1.1 functions are used (the Windows header declares nothing newer), which also keeps the code portable.

**Project location:** `C:\Users\rishi\dev\laser-escape-room`. The project was moved out of OneDrive at the start, because builds create hundreds of files that OneDrive would try to sync and lock.

## 4. Build system

`CMakeLists.txt` defines:

- **`game_core`**: a static library built from `src/core/*.cpp`. It contains no OpenGL, so it can be unit tested without a window.
- **`laser_escape`**: the game executable. It links `game_core`, `glfw` and `OpenGL::GL`. A post-build step copies `assets/` next to the executable (used by sound in Phase 2).
- **Test executables:** `test_laser`, `test_collision`, `test_interaction` (linked with `game_core` and `interaction.cpp`) and `test_camera` (compiled with `camera.cpp`). Each is registered with `add_test` so `ctest` runs all four.
- Compiler flags: `/W3 /utf-8` on MSVC, `-Wall -Wextra` elsewhere. On Windows `NOMINMAX` and `_USE_MATH_DEFINES` are defined. GLFW docs, tests and examples are switched off.

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\laser_escape.exe
ctest --test-dir build -C Release --output-on-failure
```

A fresh `git clone` builds and passes all tests (checked in Step 10).

## 5. Software architecture

![architecture](phase1/architecture.svg)

The code is split by responsibility, with one rule: **`core/` never includes OpenGL.**

| Folder | Responsibility | Depends on |
|---|---|---|
| `src/core/` | Vectors, game data types, laser tracing, collision and picking maths, level data | Nothing (standard library only) |
| `src/game/` | First-person camera, mirror aiming and hold-to-repeat | `core` |
| `src/gfx/` | Everything drawn with OpenGL: view matrices, shapes, lighting, props, beam, debug drawing | `core` |
| `src/ui/` | 2D text and crosshair | OpenGL, stb_easy_font |
| `src/main.cpp` | Window, input callbacks, the frame loop that connects everything | all of the above |
| `tests/` | Unit tests | `core`, `game` |

### 5.1 Source files and size

About **2,540 lines of C++** (source and tests, third-party headers not counted).

| File | Lines | Purpose |
|---|---|---|
| `core/vec.h` | 51 | `Vec2`, `Vec3`, dot, cross, normalize, smoothstep, 3D to 2D mapping |
| `core/types.h` | 82 | `Mirror`, `Box`, `Prop`, `Emitter`, `Sensor`, `Door`, `Room`, `LaserSegment`, `MirrorHit`, mirror helpers |
| `core/collision.h/.cpp` | 41 / 148 | Ray-segment, ray-slab (2D and 3D), ray-circle, `rayMirror`, circle-vs-box, `resolvePlayer` |
| `core/laser.h/.cpp` | 18 / 105 | `traceLaser` |
| `core/levels.h/.cpp` | 37 / 77 | Level data, `playerBlockers`, `laserBlockers` |
| `game/camera.h/.cpp` | 29 / 38 | First-person camera |
| `game/interaction.h/.cpp` | 36 / 27 | `findTargetedMirror`, `HoldRepeat` |
| `gfx/gl.h` | 12 | The single place that includes the OpenGL header |
| `gfx/view.h/.cpp` | 12 / 36 | Own perspective and lookAt |
| `gfx/draw.h/.cpp` | 29 / 129 | Grid quad, box, cylinder, disc, ring, dome |
| `gfx/lighting.h/.cpp` | 23 / 64 | Ambient, flashlight, room light |
| `gfx/props.h/.cpp` | 33 / 362 | Room, door, mirror, emitter, sensor, lab props |
| `gfx/laser_render.h/.cpp` | 18 / 100 | Beam billboards and glows |
| `gfx/debug_draw.h/.cpp` | 15 / 72 | F4 debug drawing |
| `ui/hud.h/.cpp` | 23 / 80 | HUD text, crosshair |
| `main.cpp` | 348 | Window, callbacks, frame loop, F3 overlay |
| `tests/*.cpp` | 62 / 94 / 99 / 243 | Four test programs |

## 6. Conventions (used identically everywhere)

- **World axes:** right-handed, **Y up**, metres, floor at y = 0. **-Z is north, +Z is south, +X is east.** The room spans x, z in [-5, 5] and is 3 m high.
- **Eye height** 1.6 m. **The laser** travels at y = 1.2 m. All laser maths is **2D in the XZ plane**; a 3D point (x, y, z) maps to the 2D point (x, z). In `Vec2` the second component is called `y` but holds the world **Z**.
- **Camera:** `yaw` in radians, 0 = looking north, increasing yaw turns right. `pitch` positive looks up, clamped to ±85°.
  ```
  forward  = ( cos(pitch)·sin(yaw),  sin(pitch), -cos(pitch)·cos(yaw) )
  right    = ( cos(yaw), 0, sin(yaw) )
  walkFwd  = ( sin(yaw), 0, -cos(yaw) )          // horizontal, used for W / S
  mouse:   yaw += dx·sens ;  pitch -= dy·sens    // GLFW's y grows downward
  ```
- **Mirror:** a thin vertical panel, 1.2 m wide and 1.6 m tall, centred at `pos` (y = 1.2, so it spans 0.4 to 2.0 m). It rotates about Y by `yawDeg`, exactly like `glRotatef(yawDeg, 0, 1, 0)`. With θ = yaw in radians:
  ```
  tangent (along the surface)   t = ( cos θ, 0, -sin θ )
  front-face normal             n = ( sin θ, 0,  cos θ )
  ```
  Only the **front face** (the side n points to) reflects. A beam reflects only if `d · n < 0`; the back absorbs it. In the drawing code the front is the +Z side of the mirror's local space.
- **Rotation steps:** 5° per tap, start and solution angles are multiples of 5°, yaw is kept in (-180°, 180°].

## 7. Implementation by module

### 7.1 Vector maths (`core/vec.h`)

Small `Vec2` and `Vec3` structs with the usual operators, `dot`, `cross`, `length`, `normalize`, `clampf`, `radians`/`degrees`, and `smoothstep01(t) = t²(3 - 2t)` (slow start, slow end, used for light fades and the door). `cross2(a, b) = a.x·b.y - a.y·b.x` is the 2D cross product (the z part of the 3D cross product), used by the ray-segment test.

### 7.2 Ray and collision maths (`core/collision.cpp`)

**Ray against a segment (mirrors).** Ray P + t·d, segment A to B with e = B - A. Setting them equal, `t·d - u·e = A - P` (call A - P = AP). Crossing both sides with e removes u, crossing with d removes t:

```
t = cross(AP, e) / cross(d, e)        u = cross(AP, d) / cross(d, e)
```

A hit needs `t > 0` (in front) and `0 <= u <= 1` (between A and B). `cross(d, e) = 0` means parallel.

**Ray against a box, slab method (pillar, walls, door, room).** A box is the overlap of slabs, one per axis. For each axis the ray enters the slab at `ta = (lo - p)/d` and leaves at `tb = (hi - p)/d` (swap if negative direction). The ray is inside the box between the **latest entry** and the **earliest exit**; if latest entry > earliest exit it misses. A ray parallel to a slab either always stays inside it or never. Implemented in 2D (`raySlab2D`) and 3D (`rayBox3D`).

**Ray against a circle (sensor).** With m = P - C and unit d, `|P + t·d - C|² = r²` becomes `t² + 2(m·d)t + (m·m - r²) = 0`, so `t = -b ± sqrt(b² - c)` with b = m·d, c = m·m - r². A negative discriminant means a miss. If we start inside, the far root is used.

**Picking a mirror (`rayMirror`).** A turned panel is not an axis-aligned box in world space, so the ray is moved into the mirror's own frame with dot products against its tangent (local x) and normal (local z); height is unchanged. There the mirror is an ordinary box with half sizes (0.6, 0.8, 0.15), where 0.15 is a generous half thickness that makes aiming easier. The entry distance t is the same in both frames because a rotation preserves lengths.

**Player against a box (`resolveCircleBox`).** The player is a circle of radius 0.3 m in the XZ plane. The closest point q on the box to the circle centre is the centre clamped into the box. If `|c - q| < r` they overlap, and the centre is moved to `q + (c - q)·r/|c - q|`, i.e. pushed out along the contact normal. This removes only the component of motion into the wall, so the player **slides along walls instead of sticking**. If the centre is inside the box, it leaves through the face with the smallest penetration. `resolvePlayer` repeats this against every blocking box for up to 3 passes (a corner can push into a second box) and then clamps the centre into the room, x and z in [min + r, max - r].

### 7.3 Laser tracing (`core/laser.cpp`)

`traceLaser(emitter, mirrors, obstacles, room, sensor, maxBounces = 8, hits = nullptr)` is a pure function that returns the beam as a list of straight segments and sets `sensor.hit`.

![laser flowchart](phase1/laser_flowchart.svg)

```
sensor.hit = false
P = emitter position + 0.05·d ;  d = emitter direction ;  ignore = none
repeat up to maxBounces + 1 times:
    find the NEAREST hit along P + t·d among
        mirrors (skip `ignore`)           ray vs segment (centre ± tangent·width/2)
        obstacle boxes + closed door      slab entry point
        room walls                        slab EXIT point (we are inside)
        sensor                            ray vs circle
    save segment P -> hit
    if hit a mirror and d·n < 0:  d = d - 2(d·n)n ; P = hit ; ignore = that mirror ; continue
    if hit a mirror and d·n >= 0: stop (back of the mirror absorbs the beam)
    if hit the sensor:            sensor.hit = true ; stop
    otherwise (wall or obstacle): stop
```

**Reflection formula** `r = d - 2(d·n)n` with unit n: the part of d along the normal is flipped, the part along the surface is kept. **Hand-checked example (test 1):** d = (1, 0), mirror yaw -45° gives n = (-0.7071, 0.7071), d·n = -0.7071, r = (1,0) + 1.4142·(-0.7071, 0.7071) = (0, 1), so +X turns into +Z.

**Pitfalls handled:** the `ignore` index stops the beam re-hitting the mirror it just left at t ≈ 0; the closed door and alcove walls are passed in as obstacles; `sensor.hit` is reset on every call; the bounce cap stops two facing mirrors from looping forever.

**Hit information.** For the planned physics readout (Step 14) the trace can also record, per reflection, a `MirrorHit`: mirror index, hit point, incoming direction, normal, `incidenceDeg = acos(-d·n)` and `reflectionDeg = acos(r·n)`. They are always equal, which is the law of reflection, and the F3 overlay already shows them.

### 7.4 Level data (`core/levels.cpp`)

Levels are pure data, so adding a level means adding data only. **Level 1, "Backup line":**

| Object | Value |
|---|---|
| Room | x, z in [-5, 5], height 3 |
| Spawn | (2, 1.6, 0), looking west (yaw -90°) |
| Emitter | (-4.9, 1.2, 3), direction +X |
| Sensor | (4.9, 1.2, -3), radius 0.4 |
| Mirror A | (-2.5, 1.2, 3), start yaw 30°, **solution -135°** (turns +X into -Z) |
| Mirror B | (-2.5, 1.2, -3), start yaw -30°, **solution 45°** (turns -Z into +X) |
| Pillar | x in [-0.5, 0.5], z in [2.5, 3.5] |
| Exit alcove (south wall) | side walls x = ±1 to ±1.1, z in [4, 5]; door panel x in [-1, 1], z in [4, 4.1], 2.4 m tall; exit zone x in [-0.6, 0.6], z in [4.3, 4.9] |
| Desk | x in [2.9, 4.6], z in [-4.9, -4.1], 0.77 m high (north-east) |
| Crates | three, south-west corner (one stacked) |
| Control panel | x in [1.5, 2.6], z in [4.55, 5], 1.3 m high, next to the door |

The designed solution path is emitter, mirror A, mirror B, sensor (along z = 3, then x = -2.5, then z = -3). Props are placed outside these beam corridors. Because a reflection doubles any angle error, only the exact solution angles reach the sensor, which is intended.

Helper functions: `playerBlockers` (obstacles, the door while `openAmount <= 0.9`, furniture, and a 0.8 × 0.8 m box per mirror stand) and `laserBlockers` (obstacles plus the door while closed).

### 7.5 First-person camera (`game/camera.cpp`)

`Camera` holds position, yaw and pitch, and provides `forward()`, `walkForward()`, `right()`, `look(dx, dy)` and `walk(forwardInput, rightInput, dt)`. Walking uses the horizontal vector, so looking up or down never lifts the player; diagonal input is normalised so W + D is not faster than W. Speed is 3 m/s, mouse sensitivity 0.0022 rad per pixel, pitch clamp ±85° (at exactly ±90° forward would be parallel to up and the view matrix would break).

### 7.6 Viewing pipeline (`gfx/view.cpp`)

Written by hand instead of using GLU.

- **Perspective:** `top = near·tan(fovY/2)`, `right = top·aspect`, `glFrustum(-right, right, -top, top, near, far)` with fovY = 60°, near = 0.1, far = 50. The aspect ratio is recomputed from the framebuffer size every frame, so resizing does not stretch the image.
- **LookAt:** `f = normalize(center - eye)`, `s = normalize(f × up)`, `u = s × f`. The view matrix is the **inverse** of the camera's placement: the rotation part has rows s, u, -f (OpenGL's camera looks down -Z, and the inverse of a rotation is its transpose), followed by `glTranslatef(-eye)`. The matrix is written column by column because OpenGL is column-major.

### 7.7 Drawing primitives (`gfx/draw.cpp`)

`drawGridQuad(origin, u, v, nu, nv, normal)`, `drawBox`, `drawBoxCentered`, `drawCylinder`, `drawDisc`, `drawRing`, `drawDome`. Every vertex has a normal: box faces use the face direction; the cylinder and the dome use the direction from the axis (or centre) to the surface point, which gives smooth shading. Big surfaces are split into a grid because fixed-function lighting is computed **per vertex**.

### 7.8 Lighting (`gfx/lighting.cpp`)

| Light | Setting |
|---|---|
| Global ambient | (0.05, 0.06, 0.09), very dim |
| Flashlight (`GL_LIGHT0`) | Spotlight at the eye, direction = camera forward, warm white (1, 0.95, 0.8), cutoff 22° (half angle), exponent 12 (bright centre, soft edge), attenuation 1 / 0.05 / 0.02 (constant, linear, quadratic) |
| Room light (`GL_LIGHT1`) | Positional white light at (0, 2.8, 0), cutoff 180° (not a spot), attenuation 1 / 0.02 / 0.005; diffuse and ambient scaled by a 0 to 1 level; fades in over 2 s with smoothstep |

The light positions are set **right after the view matrix and outside any pushed matrix**, because OpenGL transforms a light's position and direction by the modelview matrix current at the moment of the call. Lighting uses `GL_COLOR_MATERIAL` (so `glColor` sets the material), `GL_NORMALIZE`, and at most two lights. A `flashlightPower` multiplier is reserved for the start-up flicker.

### 7.9 Room, props and models (`gfx/props.cpp`)

All geometry is built in code from the primitives above.

- **Room shell:** floor, ceiling and four walls in 0.5 m cells, normals pointing into the room.
- **Obstacles and door:** pillar and alcove walls; the orange door panel with two dark bands, which slides up by `openAmount × height`.
- **Mirror** (object hierarchy): `glTranslatef` to the stand, then `glRotatef(yaw, 0, 1, 0)`, then everything is drawn in local coordinates, so the whole mirror turns as one object. Order matters: rotating first would swing it around the world origin. Parts: round base plate, post, four frame bars (highlight colour when targeted), dark back plate, and a pale glass panel whose front face is slightly recessed.
- **Emitter:** red box flat against the west wall with a glowing, pulsing red lens.
- **Sensor:** dark plate on the east wall, dark centre, and an emissive green ring that is dim until hit and bright and pulsing when hit.
- **Lab dressing:** desk with a glowing monitor (blinking text lines) and keyboard; three wooden crates with dark edge frames; control panel with button lights and a status bar that is red until solved and green after; warning beacon (base, emissive dome and a dark spinning paddle); wall and corner pipes with brackets; ceiling fan; exit markers inside the alcove.
- **Ceiling fan hierarchy:** rod and motor hang from the ceiling; then `glTranslatef` to the motor, `glRotatef(time·220°)` so everything below spins, and for each of four blades `glRotatef(90°·i)`, `glTranslatef` out from the hub, `glRotatef(12°)` for pitch. `glPushMatrix` and `glPopMatrix` keep each blade's transform from leaking to the next.
- **Emissive parts** (lens, sensor ring, monitor, beacon, exit markers) switch lighting off while drawn so they glow in the dark room; `glPushAttrib` and `glPopAttrib` restore the state afterwards.
- **Furniture is data** (`Level::props`): the same boxes are used for drawing and for collision, and test 10 checks that no prop is on the solution beam.

### 7.10 Beam rendering (`gfx/laser_render.cpp`)

Wide `GL_LINES` are unreliable in legacy OpenGL, so each segment is drawn as a **camera-facing quad** (billboard). The sideways direction is `cross(beamDirection, directionToCamera)`, perpendicular to both, so the quad's flat side always faces the camera; when looking straight along the beam it is nearly zero and the Y axis is used instead.

- **State:** lighting off, blending on with `glBlendFunc(GL_SRC_ALPHA, GL_ONE)` (additive: overlapping glow adds up like light), depth **test** on (walls and the pillar hide the beam), depth **writes** off (beam quads do not hide each other). Drawn after all opaque geometry.
- **Two passes:** a wide faint glow (half width 0.06, alpha 0.25) and a thin bright core (half width 0.012, colour (1, 0.25, 0.25)). Alpha pulses with `0.85 + 0.15·sin(8t)`.
- **Glow spots** (triangle fans fading to transparent at the rim, always facing the camera) at the emitter lens, at every mirror hit, and at the end of the beam (large green-white on the sensor, small red on a wall).
- **Beam to the sensor face:** the trace stops at the sensor's 0.4 m hit circle, so when the sensor is hit the drawn beam is extended to the closest point on the beam line to the sensor centre. The trace and its tests are unchanged.

### 7.11 Interaction (`game/interaction.cpp`)

- **Targeting:** `findTargetedMirror(eye, dir, mirrors, occluders, 3 m)` casts the view ray, finds the nearest mirror hit within 3 m, and ignores a mirror if the nearest blocking box (pillar, alcove walls, closed door, tested in 3D so low furniture does not hide a mirror) is closer.
- **Rotation:** Q turns the targeted mirror +5° (counter-clockwise seen from above), E turns it -5° (clockwise). The first step happens in the key-press callback so even a very quick tap counts. `HoldRepeat` then adds repeated steps while the key stays down: after a 0.25 s delay, 12 steps per second, independent of frame rate and of the operating system's key-repeat setting. The new yaw is used immediately by both `traceLaser` and `drawMirror`, so the picture always matches the maths. R resets the mirrors.

### 7.12 HUD and debug tools (`ui/hud.cpp`, `gfx/debug_draw.cpp`)

- **HUD:** drawn last with `glOrtho(0, w, h, 0, -1, 1)` (pixel units, y downward), lighting and depth test off, previous state restored with matrix and attribute push and pop. Text uses stb_easy_font; each line is drawn twice (a dark copy shifted by one pixel, then the colour) for readability. The crosshair is four short lines with a gap, white normally and green over a mirror, with the hint "Q / E: turn mirror (angle)" under it.
- **F3 overlay:** FPS, GPU name, position and angles, segment and hit counts, whether the sensor is hit, each mirror's yaw next to its solution yaw, the incidence and reflection angle of every hit, and the targeted mirror index.
- **F4 debug drawing** (depth test off, drawn over everything): collision boxes in cyan, mirror normals in yellow, the traced beam in green, hit points as red crosses. This was designed to diagnose beam direction problems, for example a swapped normal and tangent.
- Console log lines for state changes: mirror rotated to N degrees, sensor hit or lost, flashlight, room light, mirrors reset.

### 7.13 Window, input and main loop (`main.cpp`)

- **Window:** GLFW with default hints only (compatibility context), 4× multisampling requested, vsync on, 1280 × 720. The OpenGL vendor, renderer and version are printed at startup.
- **Mouse:** cursor disabled (hidden and locked) with raw mouse motion when supported; the first cursor event after capturing is ignored to avoid a jump. Esc releases the mouse, a left click captures it again, a second Esc quits.
- **Event-driven and polled input (Unit II):** one-shot actions (Esc, F, R, F3, F4, L, the first Q / E step, clicks) use GLFW callbacks; movement keys and the Q / E repeat are polled every frame.
- **Frame order (viewing pipeline):**
  1. compute delta time (clamped to 0.05 s so a lag spike cannot throw the player through a wall)
  2. read WASD, move, resolve collisions
  3. find the targeted mirror and apply Q / E repeats
  4. **trace the laser** from the current mirror angles
  5. clear colour and depth, set projection (`applyPerspective`), set view (`applyLookAt`)
  6. set the lights
  7. draw opaque lit geometry (room, obstacles, door, mirrors, emitter, sensor, props)
  8. draw the beam (blended)
  9. draw debug lines (if F4), then the HUD and text
  10. swap buffers and poll events
- A minimised window (zero width or height) skips drawing and waits for events.

## 8. Testing

Eight test programs run with `ctest` (the table lists the first six; `test_level2` and `test_layout` are described in sections 17.1 and 17.4); all pass in Release. They use an always-on `CHECK` macro instead of `assert`, which is removed in Release builds. Together they contain well over 100 individual checks.

| Program | What it verifies |
|---|---|
| `test_laser` (12 tests) | 1 yaw -45° turns +X into +Z; 2 the back of a mirror absorbs the beam; 3 the beam stops at a wall; 4 an obstacle blocks the beam; 5 sensor hit and miss (and `hit` is reset); 6 two mirrors in a chain; 7 the bounce cap stops a loop between facing mirrors; 8 **every level is solved by its solution angles and is not solved at its start angles**; 9 hit info: incidence equals reflection (45° and 60° cases, none for the back face); 10 lab props stay clear of the solution beam; 11 yaw wrapping; 12 shortcut audit (see section 16.5) |
| `test_collision` | Push-out from a box face, a corner and from inside a box; room limits; sliding along a wall in 100 small diagonal steps; Level 1: pillar, closed door, open door (player can enter the alcove), and a mirror stand are solid |
| `test_interaction` | 3D ray-box; `rayMirror` for an unturned mirror and for four yaw angles (ray along the normal hits at 1.85 m); misses above and beside a mirror; `findTargetedMirror`: nearest wins, 3 m range, blocked by a wall but not by a low crate; `HoldRepeat` gives 8 to 9 steps in one second at both 60 and 30 fps, none before the initial delay, none after release |
| `test_effects` (added in Step 12) | hash range and repeatability; flicker: valid brightness, real dips, steady outside the 1.4 s window, blends back to 1; sparks: stay within 1 m, valid alpha and size, born at the hit point, fly away on the normal's side, repeatable, no NaN for a vertical normal |
| `test_game` (added in Step 11) | the game state machine, see section 16.1; since L2-2 also sliding, the turret and Level 2 solved through the game, see section 17.2 |
| `test_camera` | yaw 0 looks north, yaw 90° looks east, right vector, positive pitch looks up, pitch clamp at ±85°, yaw wraps into (-π, π], W moves north, D moves east at 3 m/s, diagonal speed equals straight speed |

**Clean-clone check (Step 10):** a fresh `git clone` into a new folder configured, built in Release, passed all four test programs and started the game on the Intel GPU.

**Manual checks done by the student after each step:** spinning triangle (Step 1); orbiting lit test scene (3); look and walk (4); room, walls, pillar, sliding (5); dark room with flashlight, F and L keys (6); all props in place (7); beam, F3 and F4, steering the beam to the sensor by hand (8, 9).

**Not yet verified by a human:** frame rate on the Intel GPU (F3 shows it), full screen on the student's monitor and long play sessions; see section 19.

## 9. Problems met and how they were solved

| Problem | Cause and solution |
|---|---|
| NVIDIA GPU did not work | The laptop has two GPUs. The "use NVIDIA" export was removed and the game runs on the Intel GPU (OpenGL 4.6), which is more than enough for this scene |
| Build files inside OneDrive | OneDrive syncs and locks build output. The project was moved to `C:\Users\rishi\dev\laser-escape-room` |
| Flashlight cone would look blocky | Lighting is per vertex. Walls, floor and ceiling are subdivided into 0.5 m cells |
| Beam re-hits the mirror it just left | `ignore` index in `traceLaser` |
| Wide laser lines are unreliable | Camera-facing quads with additive blending |
| Beam seemed to stop 0.4 m before the sensor | The trace stops at the sensor's hit circle; the renderer extends the drawn beam to the sensor face |
| Hard to aim at a turned panel | Ray moved into the mirror's local frame, a generous 0.3 m thick box |
| Very quick Q / E taps could be missed by polling | The first step is applied in the key callback; polling only handles the repeat |
| Zero-size window when minimised | Drawing is skipped while width or height is 0 |
| Hidden bugs in beam logic | Unit tests written first (before any graphics), plus F3 and F4 debug tools |

## 10. Decisions and deviations from the original plan

- **Visual Studio 2026 Build Tools** instead of the 2022 version named in the plan (already installed, works the same).
- **Intel GPU only** (see above).
- **Project moved out of OneDrive.**
- **`MirrorHit` added to the trace result** and an optional `hits` parameter on `traceLaser`, to support the physics readout that the optics-trainer framing asks for (Step 14). Existing calls are unchanged.
- **Props are data** (`Level::props`) rather than hard-coded in the drawing code, so collision and drawing agree and a test can check beam clearance.
- **Q turns counter-clockwise, E clockwise** (seen from above).
- **Commit messages** are short plain one-liners written in the student's own style.
- **Git push is manual** (done by the student); the remote is a public GitHub repository, and the phase 1 commit is tagged `phase1`.

## 11. Mapping to the syllabus

| Syllabus topic | Where it appears |
|---|---|
| Unit II: event-driven input | GLFW key, mouse-button and cursor callbacks; polled WASD; window events (resize, minimise) |
| Unit IV: 3D transformations | `glTranslatef`, `glRotatef`, `glPushMatrix` / `glPopMatrix`; mirror, fan and beacon hierarchies |
| Unit IV: viewing pipeline | Own `glFrustum` perspective and lookAt matrix, aspect handling on resize |
| Unit IV: visible surface detection | Depth buffer; depth test on with depth writes off for the beam |
| Unit IV: lighting | Ambient, spotlight with cutoff, exponent and attenuation, positional room light, per-vertex lighting, emissive parts |
| Unit V: geometric modelling | Room, props and mirrors from boxes, cylinders, discs, rings and domes with normals |
| Unit V: object hierarchies | Mirror (stand, frame, glass), ceiling fan (motor, hub, blades), beacon |
| Unit V: collision detection | Circle-vs-box with sliding, ray-box (slab), ray-segment, ray-circle |
| Unit V: behaviour modelling | Laser reflection model, aiming, hold-to-repeat; game state machine in Phase 2 |
| CO4: real-world application | Optics trainer for school students; law of reflection shown live |

## 12. Libraries and credits

GLFW 3.4 (zlib/libpng licence), stb_easy_font 1.2 (MIT or public domain), miniaudio 0.11.26 (public domain or MIT No Attribution). Details in `CREDITS.md`. All game code, geometry and maths are original to this project; no model files, textures or shaders are used.

## 13. Development history

One commit per step, in the student's wording (oldest first):

| Commit | Message |
|---|---|
| a59508a | initial env setup and requirements check |
| cf71982 | use intel gpu only |
| 1ee54ab | laser reflection logic and unit tests |
| 601dd29 | basic shapes and camera setup |
| 50ae211 | first person camera, mouse look and wasd movement |
| 5120185 | plan: add optics trainer framing |
| 4a69e02 | level 1 room, player collision and mirror hit info |
| a4a17b6 | flashlight, ambient and room light |
| 27146e6 | mirrors, emitter, sensor and lab props |
| 4d3e86a | laser beam rendering, hud text and debug views |
| 4d6573e | mirror aiming and q/e rotation |
| 665eb43 | beam runs on to the sensor, skip drawing when minimised |
| 06846c7 | phase 1 notes, diagrams and readme (tagged `phase1`) |

## 14. Current limitations and Phase 2 plan (historical: written at the end of Phase 1; everything listed here was built later, see section 19)

**Not yet in the game:**
- the sensor does not latch and does not open the door (the door is drawn closed and blocks the player and the beam)
- the win flow, title screen, ending screen, pause (P), help overlay (H) and the physics readout panel
- sound
- the beacon and control panel already show the "solved" colours, but nothing sets the solved state yet
- **L** is a temporary test key for the room light

**Phase 2 steps:**
- **11** Game state machine (title, playing, solved, door opening, door open, level complete), latched sensor, door slide with easing, exit zone, reset, pause
- **12** Animation and effects: door slide, room-light fade on solve, beacon turning green, glow sparks at mirror hits, start-up emergency-light flicker
- **13** Audio with miniaudio: ambient hum, laser hum, mirror click, door slide, success chime (generated by a Python script)
- **14** HUD and screens: title screen, ending screen, help overlay, pause screen, and the application layer (physics readout "angle of incidence = angle of reflection", real-world line on the ending screen, "Law of reflection" in the help)
- **15** Polish and testing: frame rate, resize and fullscreen, clean-clone build, three full play-throughs; optional Level 2
- **16** Documentation: README, viva notes, report, presentation, poster, demo video, tag `final`

## 15. Appendix: key constants

| Quantity | Value |
|---|---|
| Room | 10 × 10 m, 3 m high |
| Eye height / laser height | 1.6 m / 1.2 m |
| Player radius / speed | 0.3 m / 3 m/s |
| Mouse sensitivity | 0.0022 rad per pixel |
| Pitch limit | ±85° |
| Delta time clamp | 0.05 s |
| Projection | 60° vertical field of view, near 0.1, far 50 |
| Mirror | 1.2 × 1.6 m, step 5°, picking box 1.2 × 1.6 × 0.3 m |
| Targeting range | 3 m |
| Hold-to-repeat | 0.25 s delay, then 12 steps per second |
| Max laser bounces | 8 |
| Sensor radius | 0.4 m |
| Lit surface cell size | 0.5 m |
| Flashlight | cutoff 22°, exponent 12, attenuation 1 / 0.05 / 0.02 |
| Room light | at (0, 2.8, 0), 2 s fade |
| Beam | glow half width 0.06 (alpha 0.25), core 0.012, pulse 0.85 + 0.15·sin(8t) |

### Controls

| Input | Action |
|---|---|
| Mouse | Look around |
| W A S D | Move |
| Q / E | Turn the targeted mirror +5° / -5° (hold to repeat) |
| Left click | Capture the mouse again after Esc |
| F | Toggle the flashlight |
| R | Reset the mirrors |
| F3 / F4 | Debug text / debug drawing |
| P | Pause (added in Step 11) |
| H | Help overlay (added in Step 14) |
| Enter / click | Start / play again (added in Step 11) |
| Esc | Release the mouse; press again to quit |

---

## 16. Phase 2 implementation log

### 16.1 Step 11: game state, level flow and screens

**Module:** `src/game/game.h/.cpp`, class `Game`. It contains no OpenGL, so the whole flow is unit tested (`tests/test_game.cpp`). `main.cpp` only connects the window, input and drawing to it.

**State machine** (PLAN.md section 9.7):

```
Title --start--> Playing --sensor hit--> Solved --0.8 s--> DoorOpening --2 s--> DoorOpen
DoorOpening / DoorOpen --player enters the exit zone--> next level (Playing)  or  LevelComplete
LevelComplete --Enter--> Playing (level 1)
```

- **Latching:** the first time the traced beam reaches the sensor, `solved_` becomes true and stays true even if a mirror is turned away afterwards. The live state (`sensorHitNow`) is still available, because the beam glow uses it.
- **Solved beat:** a short 0.8 s pause (sensor glows, beacon and control panel turn green), then the door starts.
- **Door and light:** for 2 s, `openAmount = smoothstep(t / 2)` slides the door up by its own height, and the room light level follows `smoothstep(t)`. The door box stops blocking the player once `openAmount > 0.9` (the same rule as `playerBlockers`), and stops blocking the beam at 0.5.
- **Exit:** when the player's centre is inside the exit zone (x in [-0.6, 0.6], z in [4.3, 4.9]) while the door is opening or open, the next level is loaded, or the ending is shown after the last level. The room stays lit on the ending screen.
- **Data-driven levels:** `loadLevel(index)` works for any entry of `allLevels()`; adding a level means adding data only.
- **Pause:** `worldTime` (used for the fan, beacon, beam pulse and every animation) and the door only advance while not paused, so pausing freezes the whole world. Walking, looking, aiming and turning mirrors are disabled while paused. R restarts the level even from the pause screen.
- **Reset (R):** mirrors back to their start angles, sensor unlatched, door closed, light off, player back at the spawn point.
- **Events:** `update()` returns a `GameEvents` record (solved, doorOpening, levelLoaded, levelComplete) that is printed to the console now and will trigger sounds in Step 13.
- **Per-frame order:** input and movement, collision, aiming and Q / E, `game.update` (traces the laser, advances the state), spawn handling, drawing.

**Screens (minimal versions, polished in Step 14):**
- **Title:** the room as a backdrop, dimmed, with the game name, "An interactive optics trainer", the story line, "Click or press ENTER to start" and the key summary. The mouse is free until the game starts.
- **Status line** at the bottom while playing: the level hint, then "Sensor hit! Power is coming back...", "The exit door is opening...", "The exit is open. Walk into the exit!".
- **Paused:** dimmed screen with "PAUSED".
- **Ending:** "Power restored. You escaped!" and "Press ENTER to play again".
- New HUD helpers: `hudDim` (transparent black layer) and `hudParagraph` (word-wrapped, optionally centred text).

**Tests** (`test_game`, about 70 checks): starts on the title screen and ignores everything there; level 1 is not solved at the start; mirror turning and reset; solving through Solved, DoorOpening and DoorOpen with each event firing once; the solve stays latched when a mirror is turned away; door and light never go backwards; walking into the exit zone does nothing before the door is open and finishes the level after; the room stays lit on the ending; restart after the ending; pause freezes the door, the clock and mirror turning, and resume continues; reset works from pause; pause is ignored on the title screen.

**Controls added:** Enter or click (start), P (pause), Enter at the ending (play again). The temporary L key was removed because the solve now drives the light.

**Known limitation:** the open door's top rises above the ceiling plane and is hidden by it, so it looks like a raised portcullis. Step 12 will check how it looks and refine it if needed.

### 16.2 Step 12: animation and effects

**What already existed** (built in earlier steps, only verified here): door slide with easing and the room-light fade (Step 11), the spinning ceiling fan and the beacon that turns green when solved (Steps 7 and 11), the pulsing beam and sensor glow (Step 8). The required solve sequence therefore already works: the sensor ring glows bright green, the beacon and control panel turn green, the door slides open, and the room light fades in.

**New in Step 12** (`src/core/effects.h/.cpp`): two small effects written as **pure functions of time**, so they need no stored state and no particle system, are unit tested, and freeze automatically when the game is paused (the time they use is `worldTime` or the level clock, which stop).

- **Start-up emergency flicker.** When a level starts (or is reset with R) the flashlight stutters for 1.4 s as if the emergency power were unstable. `flickerPower(t)` cuts time into 1/16 s slots; in each slot a hash of the slot number decides whether the light is steady or dips to 5 to 35 % brightness. The chance of a dip falls from 65 % to 0 over the 1.4 s, and the last 0.25 s blend smoothly back to full brightness. The result multiplies the flashlight's diffuse colour in `lightingUpdate`. `Game::flashlightPower()` feeds it from a level clock that restarts on every load or reset and stops while paused; on the title screen it is always 1.
- **Glow sparks.** `sparkAt(origin, normal, seed, k, time)` gives spark number k (of 8) at a mirror hit. Each spark has a hash-based random start offset, lives about 0.6 s (1.6 cycles per second) and then restarts. During its life it flies away from the surface along the mirror's normal with random sideways and upward spread, a reach of 0.25 to 0.6 m, and a small downward pull (`-0.35 t^2`); it shrinks (radius 0.042 to 0.012 m) and fades (alpha = 1 minus age). They are drawn as small additive glow dots with the same billboard routine as the beam glows, in warm white at every mirror hit, and in green at the sensor face while the beam touches it. The seed is the mirror's index, so the sparks keep their pattern when the beam changes.
- **Hash:** a small integer hash (`hash01`) turns an integer into a repeatable pseudo-random number in [0, 1); the same input always gives the same flicker and the same sparks.

**Test result worth noting:** the first version of the spark test failed because sparks could end up about 1.2 m from the hit point (a long flight plus a large drop). The effect was tuned (shorter reach, weaker gravity) so the sparks stay small, and the test passes.

**Why not a particle system:** the plan lists particle systems as out of scope. Because every spark is a closed-form function of time, there is nothing to spawn, update or delete.

### 16.3 Step 13: audio

**Sounds** (`tools/gen_sounds.py`, Python standard library only: `wave`, `struct`, `math`, `random`). All files are 22,050 Hz, mono, 16-bit and are generated, not recorded, so there are no licensing questions.

| File | Length | Kind | How it is made |
|---|---|---|---|
| `ambient.wav` | 4.0 s | loop | 55, 110 and 165 Hz sines with a very slow swell (one cycle per loop), quiet |
| `laser_hum.wav` | 2.0 s | loop | 220, 330 and 440 Hz sines with a 4 Hz amplitude wobble |
| `mirror_click.wav` | 0.05 s | one-shot | noise burst plus a 1.8 kHz tone, decaying with time constant 7 ms |
| `door_slide.wav` | 1.8 s | one-shot | white noise through a one-pole low-pass, plus a 70 Hz rumble, faded in over 0.3 s and out over 0.5 s |
| `success_chime.wav` | 1.2 s | one-shot | C5, E5, G5 (523.25, 659.25, 783.99 Hz) started 0.15 s apart, each with a 5 ms attack and a 0.35 s decay, second harmonic at 30 %, 0.1 s fade at the end |

**Seamless loops.** A loop sounds clean when its last sample flows into its first. Every sine in a loop has a whole number of cycles in the loop length (for example 55 Hz x 4 s = 220 cycles, 4 Hz x 2 s = 8 cycles), so the waveform at the end equals the waveform at the start. `tools/check_sounds.py` verifies this numerically: the jump from the last sample to the first (412 and 1240 units) is no bigger than the largest ordinary step between neighbouring samples (485 and 1459). It also checks the format, the lengths, that nothing clips (peaks 0.5 to 0.7), and that the one-shots end almost silent so they do not click.

**Audio module** (`src/audio/audio.h/.cpp`). A thin wrapper around miniaudio's high-level engine. It is the only file that defines `MINIAUDIO_IMPLEMENTATION` (the library is one header that must be compiled exactly once) and it is kept in its own `.cpp` because it is slow to compile. Unused parts of the library are switched off (`MA_NO_ENCODING`, `MA_NO_GENERATION`, `MA_NO_FLAC`, `MA_NO_MP3`) because only WAV playback is needed.

- **API:** `audioInit`, `audioShutdown`, `audioAvailable`, `audioPlay(Sfx)`, `audioSetLaserHum(bool)`.
- **Loading:** every file is decoded into memory once (`MA_SOUND_FLAG_DECODE`) as a flat, non-3D sound. Each one-shot has a pool of four copies played round robin, so the 12-per-second mirror clicks can overlap without cutting each other off.
- **Finding the files:** CMake copies `assets/` next to the executable after every build, and the module looks there first (using `GetModuleFileName` on Windows), then in `../../assets/sounds`, then in the working directory. The game therefore finds its sounds no matter which folder it is started from (checked by starting it from `C:\Windows`).
- **Robust without sound:** if the audio engine cannot start (no device) or the files are missing, `audioInit` prints one line and every other function does nothing. Both cases were tested: the game keeps running.
- **Loops never stack:** `audioSetLaserHum` is called every frame but only starts or stops the loop when the requested state changes.

**Where each sound is triggered** (`main.cpp`, from game events):

| Sound | Trigger |
|---|---|
| Ambient hum | starts with the program, plays for the whole session |
| Laser hum | while a level is being played and not paused (not on the title or ending screen) |
| Mirror click | every successful 5 degree mirror step, including each repeat while a key is held |
| Success chime | `GameEvents::solved` (the sensor is hit) and `levelComplete` (the ending) |
| Door slide | `GameEvents::doorOpening` (the 1.8 s sound matches the 2 s door) |

**Volumes:** ambient 0.35, laser hum 0.30, mirror click 0.8, door 0.9, chime 0.9.

**Verification.** Machine-checked: the audio engine starts on the student's headphones, the sound files are found from another working folder, the game runs without the assets folder, and `check_sounds.py` passes. Judged by ear by the student: timing, loudness balance and how the loops sound.

**Build notes.** On Linux and macOS, miniaudio needs the dynamic loader and threads, which `CMakeLists.txt` links (`Threads::Threads`, `${CMAKE_DL_LIBS}`, `m`) for non-Windows builds.

### 16.4 Step 14: HUD, screens and the application layer

**Why this step matters for the course:** the project is presented as an interactive optics trainer for school students (course outcome CO4, a real-world application). This step makes that purpose visible **inside the game**, not only in the slides: the player sees the law of reflection measured live, is told where it is used in the real world, and can read an explanation at any time.

**New module:** `src/ui/screens.h/.cpp` draws the full-screen overlays with the HUD helpers; `main.cpp` only decides which one to show. `uiScale(width, height)` picks a text scale between 1 and 2 so the text blocks fit the window.

| Screen | Content |
|---|---|
| Title | Game name, "An interactive optics trainer", the story line, a three-step "How to play", "Click or press ENTER to start", "Press H at any time for the controls and the law of reflection". The room is dimmed behind it. |
| Help (H) | Goal, all controls, and **Law of reflection**: "the angle of incidence equals the angle of reflection, both measured from the normal. If you turn a mirror by 5 degrees, the reflected beam turns by 10 degrees. Only the shiny front side reflects." Esc or H closes it. |
| Pause | "PAUSED" and the keys P, R, H |
| Ending | "Power restored. You escaped!", the line "You sent the laser to the sensor using the law of reflection...", and "The same principle is used in periscopes, laser security alarms, solar mirror concentrators and optical communication." |

**Physics readout (application layer).** While a mirror is under the crosshair a panel appears on the right. If the beam is reflecting off the front of that mirror it shows a **diagram** (mirror surface with hatching for the back, the dashed normal, the incoming ray, the reflected ray, and two equal arcs between the normal and each ray) and the numbers

```
Angle of incidence  = X deg      incidence  = acos(-d . n)
Angle of reflection = X deg      reflection = acos( r . n)
```

taken from the `MirrorHit` that `traceLaser` records (Step 9). The two numbers are always equal, which is the law of reflection. If the beam does not reach that mirror's front, the panel says "No laser on this mirror yet. Turn it so the beam hits its front."

**On-screen coaching** (so someone who has never seen the game can finish Level 1 from the hints alone). The line at the bottom follows what the beam is doing:

| Beam situation | Message |
|---|---|
| no mirror reflects the beam | the level hint ("The pillar blocks the laser. Aim at a mirror and rotate it (Q / E)...") |
| one mirror reflects it | "One mirror is bouncing the beam. Use the other mirror to guide it to the green sensor." |
| two or more mirrors, beam ends within 2.5 m of the sensor | "Close! Fine-tune the last mirror (Q / E) until the beam lands on the green sensor." |
| two or more mirrors, beam ends far from the sensor | "Both mirrors are bouncing the beam. Keep turning them (Q / E) until it reaches the green sensor." |
| solved / door opening / door open | "Sensor hit! Power is coming back...", "The exit door is opening...", "The exit is open. Walk into the exit!" |

The top-left corner shows "Level 1: Backup line     H = help". The crosshair turns green over a mirror and a hint shows its angle.

**HUD helpers added** (`ui/hud.cpp`): `hudTextWidth`, `hudPanel` (translucent panel with a border), `hudReflectionDiagram` (lines, arrow heads, arcs, and a dashed normal using OpenGL 1.1 line stipple), `hudDim`, `hudParagraph` (word wrap, optionally centred).

**Input rules:** H toggles the help on any screen; Esc closes the help before it does anything else; while the help is open the player cannot walk, look, aim or turn mirrors (the world keeps running, R and P still work).

**How it was verified.** A temporary hook (removed before the commit) made the game write its own framebuffer to a file at a chosen time, so each screen could be inspected as an image: title, help, pause, ending, the readout with and without a beam hit (45 deg and 45 deg in the first case), and the coaching line. Everything was laid out correctly at 1280 x 720, and the first check led to one refinement: the "Close!" message used to appear whenever two mirrors reflected the beam, even when it was far from the sensor; it now depends on the distance from the beam's end to the sensor.

### 16.5 Level 1 shortcut and the shortcut audit

**Observation (by the student, while playing).** Level 1 is designed as a two-mirror puzzle (mirror A at -135 degrees, mirror B at 45 degrees), but turning mirror A alone to **-160 degrees** also reaches the sensor. The reflection `r = d - 2(d.n)n` with n = (sin(-160), cos(-160)) = (-0.342, -0.940) turns the beam (1, 0) into (0.766, -0.643), a diagonal that passes south of the pillar (at the pillar's x range the beam is at z = 1.3, but the pillar only occupies z from 2.5 to 3.5) and ends inside the sensor's 0.4 m hit circle at the east wall. The pillar only blocks the straight path along z = 3, not the diagonal.

**Measured with the audit.** All 72 x 72 = 5,184 combinations of mirror angles in 5 degree steps were traced: **73 solve the level**, and **72 of those skip a mirror** (mirror A = -160 degrees with any angle for mirror B); only the designed pair (-135, 45) uses both. No other single angle of mirror A works, so the shortcut is a single "lucky" angle.

**Decision.** PLAN.md explicitly allowed other solutions, and the student accepted the shortcut for Level 1, so the level is unchanged. It is marked with `requireAllMirrors = false` and a comment in `levels.cpp`.

**Guard for future levels.** `Level::requireAllMirrors` defaults to true. Test 12 (`test_shortcut_audit` in `tests/test_laser.cpp`) enumerates every 5 degree combination for levels with up to three mirrors, counts the combinations that reach the sensor, and counts those whose beam bounces off fewer distinct mirrors than the level has. It prints the numbers and fails if a level that forbids shortcuts has any. It was checked in both directions: with Level 1 marked as accepted the suite passes, and with the flag temporarily set to true the test fails with exit code 1. For levels with four or more mirrors the audit is skipped (72^4 is about 27 million traces), so a smarter search would be needed before relying on it there.

**Design lesson for new levels:** a pillar between the emitter and the sensor does not force the beam through a chain of mirrors; the obstacles must cover every direct diagonal as well. The audit finds such holes automatically.

---

## 17. Level 2 "Recalibration" implementation log

Level 2 extends the game with a beam splitter, sliding mirrors, a turret that swings between three cases, and a terminal question (specification: `LEVEL2_PLAN.md`). It is built in steps L2-1 to L2-5 before the final polish.

### 17.1 Step L2-1: beam splitter trace, several sensors and the solver

**Why `traceLaser` changed.** A beam splitter (a half-silvered mirror) turns one beam into two, so the single loop of Level 1 no longer works: after a split there are two rays to follow. The trace now keeps a **stack of rays still to trace**.

```
push the emitter ray (intensity 1, depth 0, starts 0.5 m in front of the turret)
while the stack is not empty and fewer than 32 segments exist:
    pop a ray; find the nearest hit: mirrors and splitters, obstacles, room walls, ALL sensors
    save a segment with the ray's intensity
    sensor k:   sensors[k].hit = true            (this ray ends)
    mirror:     reflect on the front face (same intensity, depth + 1), absorb on the back
    splitter:   n' = the normal facing the incoming beam (so BOTH sides work)
                push the reflected ray  r = d - 2(d.n')n'   at half intensity
                push the transmitted ray d                  at half intensity
    wall / obstacle: the ray ends
    a ray never continues past maxBounces (8) reflections or splits
```

- **Intensity** halves at every split (1, 0.5, 0.25, ...). The renderer makes weaker beams dimmer (alpha scaled by the intensity, with the core never below 35 %).
- **Caps:** the bounce cap (8) still gives a chain of maxBounces + 1 segments, as in Level 1. A new segment cap (`MAX_BEAM_SEGMENTS` = 32) stops a setup that keeps splitting, for example two facing splitters (a test confirms that with the bounce cap switched off the trace stops at exactly 32).
- **Several sensors:** `sensors` is a vector; each hit flag is reset at the start of every call and set when any ray reaches that sensor, so the two branches can light two nodes at once. The game counts the level as solved when **every** sensor is lit.
- **Hit info for the readout:** a splitter records a `MirrorHit` too (flagged `splitter`, incidence = reflection, normal facing the incoming beam).
- **Level 1 is unchanged:** all Level 1 tests pass without being rewritten, because the old one-sensor signature is kept as an overload.

**Data added** (`core/types.h`, `core/levels.h/.cpp`):
- `Mirror`: `kind` (Mirror or Splitter), and rail data `railA`, `railB`, `slideSteps` (20), `slideStep`; `setSlideStep` clamps the step and derives the position by interpolation.
- `Emitter::muzzle` (how far in front of the turret centre the beam starts) and `beamDirFromYawDeg(a) = (cos a, 0, sin a)`.
- `LevelCase` (turret aim, start poses, solution poses per mirror) and `Level::cases`; helpers `caseEmitter`, `caseMirrors`, `caseCount`. Level 2 is stored in `level2()` and is deliberately **not** in the play order yet, so finishing Level 1 still leads to the ending until the case flow exists.

**Level 2 layout** (LEVEL2_PLAN.md section 2): turret at (-3.2, 1.2, 0), splitter at (-1, 1.2, 0) yaw 45 deg and 1.6 m wide, M1 on a rail along z at x = 1.5, M2 on a rail along x at z = -3, Node A at (1.5, 1.2, -4.9) on the north wall, Node B at (-4.9, 1.2, -3) on the west wall, both with radius 0.45. Turret aims 0, +10 and -10 degrees. For case 1 the geometry works out by hand: the beam hits the back of the splitter at 45 degrees, the transmitted branch continues to M1 (yaw -135 turns +X into -Z, towards Node A) and the reflected branch turns to -Z towards M2 (yaw -45 turns -Z into -X, towards Node B).

**The solver test** (`tests/test_level2.cpp`, runs in about 0.1 s). For each case it checks that the case does not start solved and that the designed solution lights both nodes, then searches **all** poses: 72 yaws x 21 rail positions = 1,512 per mirror, independently for each branch (M1 with the splitter against Node A, M2 with the splitter against Node B), and runs the combined trace on every pair of found poses to confirm that both nodes light together.

| Case | M1 poses that light Node A | M2 poses that light Node B | Combined pairs that light both |
|---|---|---|---|
| 1 (aim 0) | 9 | 9 | 81 |
| 2 (aim +10) | 8 | 18 | 144 |
| 3 (aim -10) | 11 | 5 | 55 |

So every case is solvable with a real margin (several yaws and rail positions work). The unit tests of the splitter (A1 to A9) cover: splitting from the back and from the front, hit info, intensities 1 / 0.5 / 0.25, two sensors lit together and reset on every call, a node lit by the dimmer branch, the segment cap, rail position and clamping, the muzzle offset, the turret direction helper, and the Level 1 and Level 2 data helpers.

**Shortcut audit for Level 2** (the rule the student set after finding that Level 1 can be solved with one mirror: every mirror must be needed).
- The splitter alone lights nothing, and **no single mirror lights both nodes** (0 poses for M1 and for M2, in all three cases). An unused mirror can never help the beam, only block it, so this covers every pose of the other mirror.
- With both mirrors present, every combination of a 28,224-combination coarse grid that lights both nodes uses both mirrors.
- **Information, not a failure:** a mirror can sometimes reach the *other* node (M2 alone can reach Node A in 5, 6 and 4 poses; M1 alone can reach Node B in 0, 10 and 10 poses). Both mirrors are still needed, but a case can therefore also be solved with the two mirrors "swapped". The student decided to **accept** this: it is still a valid use of the law of reflection, so only skipping a mirror is forbidden (and the audit enforces exactly that).
- A first version of the audit demanded that each node can only be lit by its own mirror; it failed in every case and was replaced because it confused cross-lighting with the real shortcut (skipping a mirror).

**Rendering changes** (`gfx/laser_render.cpp`): the drawn beam handles any number of sensors, runs on to the face of every lit sensor, draws green sparks at each, dims weaker branches, and shows a larger cool-white glow where the beam meets a splitter. A framebuffer capture of a solved Level 1 confirmed the picture is unchanged for Level 1.

### 17.2 Step L2-2: sliding mirrors and the turret

**How to try it.** Level 2 is not in the play order yet (the case flow is step L2-3), so a development switch loads it directly: `laser_escape.exe --level2`. Temporary keys there: 1 / 2 / 3 choose the case.

**Sliding mirrors.** M1 and M2 stand on a carriage that slides along a straight rail (20 steps, so 21 positions): `P = railA + (railB - railA) x step / 20`. **Z / C** move the mirror under the crosshair one step towards the start or the end of its rail (hold to repeat, about 8 steps per second); **Q / E** still turn it. A step is refused ( `Game::slideMirror` returns false) when
- the mirror has no rail (the splitter and every Level 1 mirror),
- the end of the rail is reached,
- the game is not running or is paused, or
- the 0.8 x 0.8 m stand at the new position would overlap an obstacle, the closed door, furniture, another mirror or the splitter, or the player.

The overlap tests are two small pure functions in `core/collision.cpp`: circle against box (the player is a circle of radius 0.3, plus a 5 cm margin) and box against box (two boxes overlap when they overlap on both axes; boxes that merely touch, up to float rounding, count as not overlapping). The rail is drawn as a dark floor bar with red end stops and a tick mark at every step, and each mirror stands on a carriage aligned with the rail (it does not turn with the mirror).

**Turret.** The Level 2 emitter is a freestanding turret on a pedestal. It has a current aim angle and a target aim angle (beam direction `(cos a, 0, sin a)`); every frame the current angle moves towards the target at **40 degrees per second**, the short way round (`wrapYawDeg` of the difference), and never past it. The laser is traced from the current aim, so the beam swings with the turret. Selecting a case sets the target to that case's aim and puts the mirrors back to the case's start poses; **R** restores the current case. The turret is drawn as an object hierarchy: translate to the turret, draw the fixed pedestal, then translate up to beam height and rotate the head by `-a` (because `glRotatef(theta, 0,1,0)` maps +X to `(cos theta, 0, -sin theta)`); the head is modelled pointing along +X, with a barrel and a glowing lens just before the beam's start (0.5 m in front of the turret centre).

**Beam splitter drawing.** A splitter has a teal frame and a stand; its pane is **translucent** and is drawn after all opaque objects with normal alpha blending `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` and depth writes switched off, so the beams behind it stay visible and objects drawn later are not hidden by it. A splitter cannot be turned (`turnMirror` refuses it); targeting it shows "Beam splitter (fixed)" and the physics readout works on it too.

**Sensors on any wall.** Node A is on the north wall and Node B on the west wall, so `drawSensor` now picks the nearest wall from the sensor's position (the larger of |x| and |z|) and turns its local frame about the vertical axis so that it faces into the room.

**Tests added.** `test_collision`: circle and box overlap tests (touching, overlapping, corner cases). `test_interaction`: the slide key repeats about 8 times per second against 12 for turning. `test_game` (Level 2 as a test level): the splitter is fixed; sliding moves M1 by 0.14 m per step and stays on its rail; the splitter and an invalid index have no rail; the ends of the rail stop the movement (15 steps from step 5 to 20); a slide is refused when the player stands where the stand would go and works again after the player leaves; a stand cannot slide into the splitter's stand (checked with a custom rail); no sliding or turning while paused; the turret reaches +10 degrees in 5 frames at 2 degrees per frame without overshooting, the beam's first segment points at +10 degrees, going from +10 to -10 passes through 0 and takes 0.5 s, a snap jumps at once, pausing freezes the turret; R restores the current case; a Level 2 case is solved through the real game (both nodes lit, solved event fired) and lighting only Node A does not solve it; Level 1 has no turret or rails.

**Two test-writing lessons worth noting.** My first "far from the rails" test position was Level 1's spawn point, which happens to be right next to M1's rail in Level 2, so the game correctly refused to slide a stand onto the player; and two stands that exactly touch were counted as overlapping because of a 1e-8 rounding error, which led to the tolerance in `boxesOverlap2D`.

**Verification.** Images saved from the game's own framebuffer (temporary hook, removed before the commit): Level 2 overview, case 1 solved (turret beam, translucent splitter, two beams, both nodes lit), the turret aimed at -10 degrees, and a rail mirror under the crosshair with its hint "Q / E: turn (-90 deg)  Z / C: slide (5 / 20)".

**Not done yet (next step L2-3):** the terminal and the reflection question, the case intro / align / clear flow with the 0.5 s hold, the transition from Level 1 into Level 2, and the Level 2 HUD and sounds for sliding.

### 17.3 Step L2-3: case flow, terminal and level select

**Play order.** Title screen (level select) -> Level 1 -> Level 2 -> ending -> back to the title screen. Level 2 is now the second entry of `allLevels()`.

**Level select (extra request, not in LEVEL2_PLAN.md).** The title screen shows two plain buttons, "LEVEL 1" and "LEVEL 2". Click one or press 1 / 2 (Enter or Space starts Level 1). Level 1 still leads on into Level 2; Level 2 can also be played directly. The ending returns to the title screen so a level can be chosen again. `Game::startGame(index)` clamps the index; `Game::returnToTitle()` shows Level 1 as the backdrop. The click test needs the button rectangles in framebuffer pixels while the cursor is in window coordinates, so the cursor is scaled by `framebuffer size / window size`.

**Case flow** (`game/game.cpp`). Level 2 is played as three cases in one room. Each case is a small state machine:

```
CaseIntro  (mirrors at the case's start poses, turret swings, laser OFF, terminal waits)
   --T near the terminal--> Question (overlay)
   --correct answer--> Playing  (laser ON: the "align" phase)
   --both nodes lit for 0.5 s without a break--> CaseClear (chime, nodes stay lit, 1.6 s)
   --> next case: CaseIntro            after the 3rd case: Solved -> DoorOpening -> DoorOpen -> exit -> ending
```

- **Laser off:** in `CaseIntro` and `Question` nothing is traced, the beam and all sensors are dark, and the turret lens is dark. Mirrors can still be moved in `CaseIntro`; they are locked while the question is open and during `CaseClear`.
- **Hold time:** `litTime` grows only while BOTH nodes are lit and is reset to 0 the moment either goes dark, so a beam that merely sweeps across a node (for example while the turret swings) cannot clear the case. A bar in the HUD fills while it counts.
- **Terminal:** `terminalNearby()` is true within 1.8 m of the terminal in `CaseIntro`; `openTerminal()` (key T) opens the question, the player cannot move or look while it is open, and Esc or T closes it.
- **Reset (R):** Level 1, and Level 2 after the final solve, start over. During a case only the current case's mirrors return to their start poses; an answered question stays answered; R closes an open question and is ignored during the short `CaseClear`.
- **Events** for sounds and logs: `caseCleared`, `caseStarted` (plus the existing `solved`, `doorOpening`, `levelLoaded`, `levelComplete`). Level 2 sets `solved` only after the last case, so the existing door sequence is reused unchanged.

**The reflection question** (`core/question.cpp`). The terminal asks: "The beam hits the splitter at i degrees to its normal. What is the angle of reflection?" with `i = round(acos(|d . n|))` computed from the case's real beam direction `d` and the splitter normal `n` (45, 35 and 55 degrees for the three cases). The correct option is `i`. The two wrong options are believable mistakes taken from `{ 90 - i, 2 i, round(i / 2), 180 - i }`, never equal to `i`, never duplicated and always between 1 and 179; if fewer than two remain (for example at 90 degrees) nearby values `i +- 10, 20, ...` fill the gap. A seeded hash (the case number) chooses which two are used and which option position (1, 2 or 3) is correct, so the same case always shows the same question but the right answer is not always the first one. A wrong answer shows "Not quite. The angle of reflection equals the angle of incidence. Try again." with no penalty. This is the teaching goal of the level: the player must read the angle and apply the law of reflection before the laser is powered.

**Terminal object and HUD.** The terminal is a solid console in the south-west corner whose screen pulses amber while it waits (faster when the player is within reach) and stays green once the laser is powered. The HUD shows "Case n / 3", NODE A and NODE B (green when lit, red when dark), the hold bar, and a status line that follows the situation ("Press T to use the terminal", "Node A is lit. Now light Node B too...", "Both nodes are lit. Hold steady!", "Case cleared! Recalibrating the turret..."). The help overlay lists T, 1 / 2 / 3 and Z / C.

**Sounds** (generated by `tools/gen_sounds.py`, verified by `tools/check_sounds.py`): `slide.wav` (0.18 s, every slide step), `terminal_open.wav` (0.14 s, two blips), `terminal_wrong.wav` (0.30 s, low buzzer), `power_up.wav` (0.9 s, rising sweep with a crackle when the laser powers on). The existing chime plays for a cleared case. The plan also names a sound for the beam hitting the splitter; the crackle at the end of the power-up sweep covers that moment, so no extra file was made.

**Tests.** `test_game` now plays the whole game through the real flow: Level 1 to its exit, then Level 2 (terminal, wrong answer, retry, correct answer, align, hold, clear, next case, three cases, door, exit) to the ending, then the title screen. It also checks: the laser and sensors are dark in the intro even with the mirrors in the solution poses, the terminal only works near it, the question is not available while the laser is on, mirrors are locked during the question and the celebration, a beam that leaves a node resets the 0.5 s hold, R's rules, the next case's start poses and turret target, and level select and return to the title. `test_level2` adds: the furniture of Level 2 stays clear of every case's solution beam, and the question generator is valid for every incidence angle from 1 to 89 degrees with ten seeds (correct option present exactly once, options distinct, in range, wrong ones never equal to the angle), repeatable, varies the correct position, and matches the real angles 45 / 35 / 55. The older per-level tests in `test_laser` (solvability, props, shortcut audit) skip levels with cases, which are checked in `test_level2`.

**Verification.** A temporary hook (removed before the commit) saved the game's own framebuffer, so the new screens were inspected as images: the title screen with its level buttons, the amber terminal with its "Press T" prompt, the question overlay with the three options, the wrong-answer message, Node A lit with its coaching line, and a cleared case with both nodes green. Not verified by a person yet: the mouse hover highlight and clicking the level buttons, the timing and volume of the four new sounds, and how the 0.5 s hold feels.

**A Windows detail worth remembering:** `NEAR` is a macro defined by the Windows headers (it expands to nothing), so it cannot be used as a variable name; this broke a first version of the temporary test hook.

### 17.4 Step L2-4: room dressing and the status panel

**Goal.** Make Level 2 look like a networking lab and make the status panel say what is happening, without ever putting furniture in the way of a beam or of the player.

**Furniture is data, and tall furniture blocks the beam.** Props gained a flag `blocksLaser`. Server racks (2.1 m tall) and the workbench (with its monitors) set it, and `laserBlockers` adds them to the obstacles, so the beam stops at a rack instead of passing through it, and mirror targeting cannot see through them. Because the solver, the shortcut audit and the case flow all use `laserBlockers`, they automatically test the room with the furniture in place; the designed solutions still light both nodes, and the solution counts and the audit results are unchanged.

| Prop | Where | Notes |
|---|---|---|
| 6 server racks | east wall, x 4.0 to 4.9, z -3.0 to 1.75 | 9 units and 36 LEDs each; the beam stops at them |
| Workbench | west wall, x -4.9 to -4.2, z -2.2 to 0.8 | 3 monitors, keyboards, oscilloscope, cable reel; 0.8 m clear of Node B's beam |
| Optical table | south-east, x 2.4 to 4.8, z 3.6 to 4.5 | hole grid, optical posts with mirrors, red laser head |
| Control panel with beacon | west of the door | same prop as Level 1 |
| Terminal, turret pedestal | as in L2-3 / L2-2 | |
| Cable trays and cables | ceiling, 2.7 m | decoration only, far above the beam (y = 1.2) |

**The rack LEDs** are small emissive blocks. Every LED gets its colour (60 % green, 25 % amber, 15 % blue), its blink rate (1.5 to 6.5 Hz) and its phase from a hash of its index, so the pattern looks random but is repeatable: `on = sin(time x rate + phase) > 0.15`. Three modes: normal blinking; all LEDs flash green together at 5 Hz while a case is cleared (`CaseClear`); all LEDs steady green once the level is solved.

**3D text on the status panel.** The panel's screen shows "NO POWER" in pulsing red until the level is solved and "POWER ON" in green afterwards, on both levels. The text is drawn with the same bitmap font as the HUD: the font gives quads in "pixels" with y downward, so the code scales them to metres, flips y, and rotates 180 degrees about the vertical axis so the text reads left to right for a viewer standing north of the panel (looking south). It is drawn with lighting off, like every glowing part.

**Layout test** (`tests/test_layout.cpp`). A room full of furniture can accidentally wall the player off. The floor is cut into 5 cm cells; a cell is walkable if a player circle of radius 0.3 m centred there touches no solid box and stays inside the room; a flood fill from the spawn point finds everything reachable on foot. For both levels, and for every combination of the two rail mirrors at the ends of their rails (the worst cases), it checks that the spawn is walkable, that the terminal is usable with the door closed, that the exit zone is reachable with the door open, that every mirror can be approached within 2 m, and that at least 97 % of the free floor is reachable (no hidden pockets). A second, information-only pass uses a wider player (0.4 m) to report tight squeezes.

**Finding in Level 1 (reported, not changed).** The first version of the test used 10 cm cells and reported that Level 1's exit was unreachable. The cause is real: the pillar's south face is at z = 3.5 and the alcove walls begin at z = 4.0, a gap of only 0.5 m for a 0.6 m wide player. The exit can only be reached through a thin diagonal gap between the pillar's south-east corner and the alcove wall's north-west corner (distance between the two corners 0.707 m, so about 0.1 m of slack). With 5 cm cells the test confirms that it is reachable, but the "wider player" pass shows how tight it is. Level 2 has no such spot. **Fixed:** the pillar is now thinner in z (2.7 to 3.3 instead of PLAN.md's 2.5 to 3.5). It still blocks the beam along z = 3 and leaves a 0.7 m gap to the alcove. All tests were re-run: the shortcut audit gave the same numbers (73 of 5,184 combinations solve Level 1, 72 of them skip a mirror), and the layout test now finds no tight squeeze in either level (its information pass was changed to a player 10 % wider, radius 0.33 m, because a 0.7 m gap can never satisfy a 0.8 m wide test player).

**Verification.** Images saved from the game's own framebuffer (temporary hook, removed before the commit): the rack row with blinking LEDs, the workbench with monitors, the optical table, the hanging cables, all racks flashing green during a cleared case, and the status panel in three states (Level 1 "NO POWER", Level 1 "POWER ON", Level 2 "NO POWER"). Not verified by a person yet: how the blinking feels and how bright the LEDs look in the dark room.

### 17.5 Step L2-5: tuning, play-testing and the `level2` tag

**What was done.** No new game features. Two groups of tests were added and the documents were brought up to date.

**Effort and forgiveness (test D in `tests/test_level2.cpp`).** For every case the test lists all poses of each rail mirror that light its node, combines them, and picks the pair needing the fewest key presses from the case's start state (turn presses = angle difference / 5 degrees; slide presses = difference in rail steps). Results: 20, 12 and 11 key presses for cases 1, 2 and 3; an informed player needs about 25 s per case (estimated from key-repeat rates, not measured on a human); each solution has 2 to 4 neighbouring poses that also work. The checks require the start to be at least 6 presses from a solution, an estimate of at most 60 s, and at least 2 working poses around each solution.

**Tuning.** The plan's tuning order (node radius 0.45 to 0.5, then 2.5 degree steps, then case angles) was not needed: all numbers are inside the targets.

**Three scripted play-throughs (`tests/test_game.cpp`).** One Game object plays Level 2 three times in a row: a plain run, a run with a wrong answer, R in the middle of case 1 and a pause, and another plain run. After each ending the game returns to the title and the next run starts from case 1 with the laser off and the start poses restored.

**What is not verified.** The feel of the controls and the real time a person needs. The student's own three play-throughs remain; the tag can be moved if bugs are found. Result: 8 of 8 test programs pass.

## 18. Step 15: polish and checks

- **Resize and minimise:** the viewport and the aspect ratio are read from the framebuffer every frame, and a minimised window (size 0) skips drawing, so resizing needed no change.
- **Full screen (new):** F11 calls `glfwSetWindowMonitor` with the primary monitor's video mode; leaving full screen restores the remembered window position and size. Not tested on a second monitor.
- **Frame rate:** the delta time is clamped to 0.05 s and vsync is on; F3 shows the measured FPS. I could not measure it on a screen myself, so the student should note the F3 value in the report.
- **Clean clone:** `git clone` into a new folder, configure, build in Release, 8 of 8 tests pass, and the executable starts on the Intel UHD GPU with audio ready.
- **Not verified by me:** three full human play-throughs of both levels.

## 19. Final status (end of Step 16, documentation part)

**What the game is now.** A first-person OpenGL (fixed-function, C++17, GLFW, miniaudio, stb_easy_font) optics trainer with two levels, started from a title screen with two level buttons.

| | Level 1 "Emergency Power" | Level 2 "Recalibration" |
|---|---|---|
| Idea | One laser, two turnable mirrors, one sensor; the pillar blocks the straight path | A beam splitter divides the beam; two sliding, turnable mirrors must light two network nodes at the same time |
| Controls used | W A S D, mouse, Q / E, F, R, P, H | the same plus Z / C (slide) and T (terminal question) |
| Win | Sensor lit, door opens, walk into the exit | Three cases, each: answer the terminal question, light both nodes for 0.5 s; after case 3 the door opens |
| Room | Emergency lab: desk, crates, control panel, ceiling fan, beacon | Network lab: server racks with blinking LEDs, workbench with monitors, optical table, cable trays, turret emitter |

**Where Level 2 is documented:** 17.1 beam splitter and ray stack, 17.2 sliding mirrors and turret, 17.3 case flow and terminal question, 17.4 room dressing and layout test, 17.5 tuning and play-throughs.

**Later changes to Phase 1 text.** (a) Level 1's pillar is z 2.7 to 3.3, not 2.5 to 3.5 (section 10 and 16). (b) `traceLaser` is now a ray stack that supports a beam splitter and several sensors (17.1). (c) Mirrors may have rails (17.2). (d) The title screen has level buttons (17.3). (e) F11 toggles full screen (18).

**Tests.** 8 test programs, all passing in Release: `test_laser`, `test_collision`, `test_interaction`, `test_camera`, `test_effects`, `test_game`, `test_level2`, `test_layout`. They include an exhaustive Level 2 solver (72 yaws x 21 rail positions per mirror), a shortcut audit, a furniture-reachability flood fill and scripted play-throughs of both levels. A clean clone builds and passes them.

**Known limitation (kept on purpose).** Level 1 can be solved with the first mirror alone at about -160 degrees; 72 of 5,184 mirror combinations skip a mirror. The student accepted this for Level 1; Level 2 is audited so that no single mirror lights both nodes.

**Honest list of what is not verified.** Frame rate (read with F3), full screen on the student's monitor, the feel of the controls and the loudness of the sounds, and three human play-throughs of each level. The author of this log cannot see the window or hear audio.

**Development history, continued** (one commit per step, oldest first): 7230ad3 implementation report; f8d2865 game states, door and win flow; b3501a0 start-up flicker and mirror sparks; 759ad4b sound effects with miniaudio; db90741 help screen, physics readout and polished screens; 140f1e3 shortcut audit test; 863eb26 beam splitter trace, multi-sensor and Level 2 solver; 706c27a swapped mirror solutions accepted; dd1cd61 sliding mirrors, turret and translucent beam splitter; c5f0bf5 Level 2 case flow, terminal question and level select; 146e797 simpler level buttons; 204c4b7 Level 2 network lab dressing, status panel and layout test; 3420ef1 thinner Level 1 pillar; d645708 tuning checks and play-through tests; a4d4c67 F11 full screen; 9822896 Step 15 notes. Tags: `phase1`, `level1-complete`, `level2`.

**Still to do (agreed to be done later):** viva notes review and practice, project report, presentation, poster, demo video, final `CREDITS.md` check, tag `final`.
