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
- **Tests (Step 2):** 8 tests with an always-on `CHECK` macro (plain `assert` disappears in Release builds). Test 8 proves every level is solvable and does not start solved.

## Step 3 - Viewing pipeline and drawing helpers (src/gfx/view.cpp, draw.cpp)

- **Pipeline per frame:** clear colour + depth → `GL_PROJECTION`: `applyPerspective` → `GL_MODELVIEW`: `applyLookAt` → set lights → draw objects (each inside `glPushMatrix`/`glPopMatrix` with its own `glTranslatef`/`glRotatef`).
- **Perspective (our gluPerspective):** `top = near · tan(fovY/2)`, `right = top · aspect`, then `glFrustum(−right, right, −top, top, near, far)`. Near must be > 0, otherwise the depth buffer breaks. The aspect ratio is recomputed every frame from the framebuffer size, so resizing doesn't stretch the image.
- **LookAt (our gluLookAt):** `f = normalize(center − eye)`, `s = normalize(f × up)`, `u = s × f`. The view matrix is the **inverse** of the camera's placement: the rotation's rows are s, u, −f (a rotation's inverse is its transpose), then `glTranslatef(−eye)`. OpenGL's camera looks down −Z, hence −f. OpenGL matrices are **column-major**.
- **Depth buffer:** stores the distance of the nearest surface drawn so far at each pixel; a new pixel is drawn only if it is nearer. This is visible-surface detection (Unit IV), so drawing order doesn't matter for solid objects.
- **Normals:** each vertex needs `glNormal3f` for lighting. Box faces use the face direction; the cylinder side uses `(cos a, 0, sin a)` per vertex so it looks round (smooth shading). Large surfaces are split into a grid because fixed-function lighting is calculated **per vertex**.
- `glTranslatef` then `glRotatef` = the object spins about its *own* centre. The reverse order would swing it around the world origin.

## Step 4 - First-person camera and input (src/game/camera.cpp, main.cpp)

- **Camera = position + yaw + pitch.** `forward = (cos p · sin y, sin p, −cos p · cos y)`. yaw 0 looks north (−Z), larger yaw turns right. The view matrix comes from `applyLookAt(eye, eye + forward, up)`.
- **Walking uses a horizontal vector** `(sin y, 0, −cos y)` and right `(cos y, 0, sin y)`, so looking up or down never makes you fly. Diagonal input is normalised so W+D is not faster than W.
- **Pitch is clamped to ±85°.** At exactly ±90° the forward vector is parallel to the up vector, `f × up` is zero and the view matrix breaks (the view would flip).
- **Mouse look:** the cursor is disabled (hidden + locked) and each cursor-position event gives movement since the last one. `yaw += dx · sens`, `pitch −= dy · sens` (screen y grows downward). The first event after capturing is ignored so the view does not jump.
- **Event-driven vs polling (Unit II):** one-shot actions (Esc, click) use callbacks; movement keys are polled every frame with `glfwGetKey` for smooth motion.
- **Delta time:** movement = speed × dt so speed is the same at any frame rate. dt is clamped to 0.05 s so a lag spike cannot throw the player through a wall (matters from Step 5).

## Step 5 - Room and collision (src/core/collision.cpp, src/gfx/props.cpp)

- **Room = 6 grid surfaces.** Each wall, the floor and the ceiling are built with `drawGridQuad` in 0.5 m cells, with the normal pointing **into** the room. Lighting is per vertex, so big flat quads would show no flashlight spot (Step 6).
- **Player = circle (radius 0.3) in the XZ plane;** every obstacle is a 2D box. This is collision detection with a simple bounding volume (Unit V).
- **Circle vs box:** find the point of the box closest to the circle centre (clamp the centre into the box). If it is nearer than r, push the centre away from that point along the line joining them, so the distance becomes exactly r. That push direction is the contact normal, which gives **wall sliding for free**: only the component into the wall is removed.
- **Centre inside the box:** leave through the face with the smallest penetration.
- **Room limits:** clamp x and z to `[min + r, max − r]`.
- **Why a few passes:** pushing out of one box can push into another (corners), so we repeat up to 3 times.
- **Why dt is clamped:** with a huge step the player could jump past a thin wall before the check runs (tunnelling).
- **Door:** it blocks only while `openAmount <= 0.9`, then the player can walk into the alcove (Step 11).
- **Application link (CO4):** the same trace records `incidenceDeg` and `reflectionDeg` per mirror hit, which the HUD will show as the law of reflection.

## Step 6 - Lighting (src/gfx/lighting.cpp)

- **Fixed-function lighting model:** colour at a vertex = ambient + diffuse (+ specular, unused). Diffuse = light colour × material colour × max(0, N·L), where N is the vertex normal and L the direction to the light. That is why every vertex needs a correct normal.
- **Ambient** is a very dim global light so the room is nearly dark without the flashlight.
- **Flashlight = spotlight (LIGHT0).** Position = eye (w = 1, a point light), direction = camera forward. `GL_SPOT_CUTOFF` 22° is the half-angle of the cone; `GL_SPOT_EXPONENT` 12 makes the centre brighter and the edge fade smoothly (brightness ∝ cos(angle)^exponent).
- **Attenuation:** brightness is divided by `constant + linear·d + quadratic·d²`, so light fades with distance.
- **Why the light is set after `applyLookAt`:** OpenGL transforms a light's position and direction by the modelview matrix that is current when `glLightfv` is called. Doing it right after the view matrix puts the light in world space, so it follows the camera correctly.
- **Per-vertex lighting:** colours are computed only at vertices and interpolated (Gouraud shading). That is why the walls are cut into 0.5 m cells: with a 4-corner wall the spot would be invisible.
- **Room light (LIGHT1):** positional light at the ceiling, with cutoff 180° (no cone). Its intensity is multiplied by `smoothstep(progress)`, so it fades in smoothly instead of popping on.
- At most 2 lights are used (fast, and enough).

## Step 7 - Props and models (src/gfx/props.cpp, draw.cpp)

- **Everything is modelled from primitives** (boxes, cylinders, discs, rings, domes) built with `glBegin/glEnd`. No model files, no textures (geometric modelling, Unit V).
- **Object hierarchy (nested transformations):** the mirror is `glTranslatef` to its stand, then `glRotatef(yaw, 0,1,0)`, then its parts are drawn in local coordinates, so the whole mirror turns as one object. Order matters: rotate first and it would swing around the world origin instead of its own centre.
- **Ceiling fan hierarchy:** translate to the motor → rotate by the fan angle (everything below spins) → for each blade: rotate 90°·i, translate out from the hub, tilt 12°, draw. `glPushMatrix/glPopMatrix` keep each blade's transform from leaking into the next one.
- **Emissive parts (laser lens, sensor ring, monitor, beacon):** lighting is switched off so they show their own colour and glow even in a dark room. `glPushAttrib/glPopAttrib` restores the previous state.
- **Mirror front/back:** the glass is on the local +Z side and recessed behind the frame; the back is a dark plate. This matches the maths: only the side the normal points to reflects.
- **Props are data** (`Level::props`): the same boxes are used for collision and for drawing. Test 10 proves furniture never sits on the solution beam.
- **Dome normals:** for a sphere the normal at a point is the direction from the centre to that point, which gives smooth shading.

## Step 8 - Laser rendering (src/gfx/laser_render.cpp, debug_draw.cpp, ui/hud.cpp)

- **The beam is drawn from the same data the maths produced:** `traceLaser` runs every frame on the current mirror yaws and returns segments; the renderer only draws them. So the picture can never disagree with the logic.
- **Why billboards:** wide `GL_LINES` are unreliable in legacy OpenGL. Each segment becomes a quad whose sideways direction is `cross(beamDirection, directionToCamera)`, so it is perpendicular to both and its flat side always faces the camera. When we look straight down the beam that cross product is ~0, so we fall back to the Y axis.
- **Additive blending** `glBlendFunc(GL_SRC_ALPHA, GL_ONE)`: result = source·alpha + existing colour. Overlapping glow adds up brighter, which looks like light. Two passes: a wide faint glow and a thin bright core.
- **Depth test on, depth writes off:** walls and the pillar still hide the beam (test), but beam quads do not block each other or things drawn later (no write). It must be drawn **after** all opaque geometry, otherwise blending would use the wrong background.
- **Frame order:** clear → projection → view → lights → opaque objects → beam (blended) → debug drawing → HUD text.
- **HUD:** `glOrtho(0, w, h, 0, -1, 1)` gives pixel coordinates with y downward; lighting and depth test are disabled; the previous state is restored with `glPushAttrib/glPopAttrib` and matrix push/pop.
- **F4 debug drawing** shows the normals, hit points and collision boxes, so a wrong beam direction can be diagnosed by looking (e.g. normal and tangent swapped).

## Step 9 - Mirror targeting and rotation (src/core/collision.cpp, src/game/interaction.cpp)

- **Picking = casting a ray from the eye along the view direction** (`eye + t·forward`) and finding the nearest thing it hits within 3 m.
- **Why the mirror test is done in the mirror's local frame:** a turned panel is not an axis-aligned box in world space, so the slab test would not work directly. We express the ray origin and direction in the mirror's own axes with dot products (`local x = (cos θ, 0, −sin θ)`, `local z = (sin θ, 0, cos θ)`); there the mirror is a plain box `[−0.6, 0.6] × [−0.8, 0.8] × [−0.15, 0.15]` and the slab test applies. The entry distance `t` is the same in both frames because a rotation keeps lengths.
- **Slab method in 3D:** for each axis find the t where the ray enters and leaves the pair of planes; the ray is inside the box between the latest entry and the earliest exit; if latest entry > earliest exit it misses.
- **Occlusion:** a mirror behind the pillar must not be targetable, so the nearest blocking box (3D ray test) must be farther than the mirror.
- **Rotation:** Q/E change `yawDeg` by 5°; the same `yawDeg` is used by `traceLaser` and by `drawMirror`, so the beam always matches the picture. Yaw is wrapped into (−180°, 180°].
- **Event-driven + polled input:** the key press callback gives the first step (a very quick tap cannot be missed); polling `glfwGetKey` each frame with `HoldRepeat` gives smooth repeat at 12 steps/s, independent of frame rate and of the operating system's key-repeat setting.
- **Why exact angles are needed:** reflecting doubles any angle error, so one 5° step off turns the beam 10° and it misses the next mirror or the sensor 6–7 m away.

## Step 11 - Game state and level flow (src/game/game.cpp)

- **State machine (behaviour modelling, Unit V):** Title, Playing, Solved, DoorOpening, DoorOpen, LevelComplete. Each frame `update` decides the next state from the current one, the laser result and the player position.
- **Why the sensor latches:** the puzzle is "solved" once; moving a mirror afterwards must not close the door again. `solved_` is set once and only cleared by a reset.
- **Door easing:** `openAmount = smoothstep(t / 2 s)` = 3t^2 - 2t^3: slow start, fast middle, slow end. The door is drawn translated up by `openAmount x height`, and removed from collision once `openAmount > 0.9`.
- **Pause:** the game keeps its own clock (`worldTime`) that stops while paused; everything animated uses it, so the whole world freezes, not just the movement.
- **Game logic is separate from OpenGL,** so it can be unit tested without a window. `main.cpp` only reads the game state and draws it.
- **Data-driven levels:** `loadLevel(index)` copies the level's mirrors and door into the game; a new level is only data in `levels.cpp`, and the solvability test (test 8) checks it automatically.
- **Exit check:** a point-in-rectangle test of the player's centre against the exit zone (a simple form of trigger detection).

## Step 12 - Animation and effects (src/core/effects.cpp)

- **Animation = a transformation that changes with time.** The fan angle is `time x 220 deg/s`, the beacon paddle `time x 240`, the door `translate(0, smoothstep(t) x height, 0)`, the room light `smoothstep(t)`. Each frame the object is simply drawn with a different parameter.
- **Easing:** `smoothstep(t) = 3t^2 - 2t^3` starts and ends slowly, so the door and the light do not move mechanically.
- **Sparks as pure functions of time:** position = `origin + direction x reach x life + gravity x life^2`, where `life = fract(time x rate + random offset)` repeats every ~0.6 s. No stored particles, so nothing to update or free, and paused time freezes them.
- **Pseudo-random but repeatable:** an integer hash gives each spark its own direction, speed and phase; the same inputs always give the same picture.
- **Start-up flicker:** the flashlight brightness is multiplied by a value that randomly dips during the first 1.4 s and then settles; it is applied to the light's diffuse colour, so the fixed-function lighting does the rest.
- **Additive blending again:** sparks use the same billboard glow as the beam: bright dots that add to what is behind them, with depth writes off.

## Step 13 - Audio (src/audio/audio.cpp, tools/gen_sounds.py)

- **Sound is a list of samples.** A 22,050 Hz mono sound has 22,050 numbers per second; each sample of a sine tone is `sin(2 pi f t)`. We generate every effect in Python and write it as a 16-bit WAV file.
- **Seamless loop:** the end of the sound must join the start without a jump. Using a whole number of cycles of every sine in the loop length makes the end phase equal the start phase (55 Hz x 4 s = 220 cycles).
- **Envelope:** a click or chime is a tone multiplied by a curve (quick attack, exponential decay). The decay to near zero at the end avoids a pop.
- **Library vs our code:** miniaudio does the hard part (talking to the sound device, mixing, decoding); our wrapper only loads files and plays them at the right game events. The game also works if audio fails.
- **Event driven:** sounds are triggered by game events (`solved`, `doorOpening`, a mirror step), not by polling the state, so each sound plays exactly once per event.
- **Pool of voices:** each one-shot has 4 copies played round robin, so overlapping clicks do not cut each other off.
- **Loops start only on a change:** calling `audioSetLaserHum` every frame is safe because it acts only when the requested state differs, so loops cannot stack.

## Step 14 - HUD, screens and the application layer (src/ui/)

- **2D overlay in a 3D program:** the HUD is drawn last with `glOrtho(0, w, h, 0, -1, 1)`, so coordinates are pixels and y grows downward. Lighting and the depth test are switched off, the 3D matrices are pushed and restored, so the overlay never disturbs the 3D state.
- **Transparency:** the dimmed backgrounds use normal alpha blending `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` (new colour x alpha + old colour x (1 - alpha)), unlike the beam, which uses additive blending.
- **The law of reflection, measured:** incidence angle = `acos(-d . n)` (angle between the reversed incoming beam and the normal), reflection angle = `acos(r . n)`. They come out equal because `r = d - 2(d . n)n` mirrors `d` about the surface. The game displays them live, so the physics is visible, not just implied.
- **Why a reflection doubles an error:** turning the mirror by a changes the normal by a, so both the incidence and reflection angles change by a and the beam direction changes by 2a (the help screen says this too).
- **Application (CO4):** an optics trainer for school students; periscopes, laser alarms, solar mirror concentrators and optical communication use the same law.
- **Why the diagram uses a stipple pattern:** the dashed normal line is drawn with `glLineStipple`, an OpenGL 1.1 feature, so no newer functions are needed.
- **Adaptive hints:** a small decision rule on what the beam is doing (number of bounces, distance of its end to the sensor), not a script, so it works for any mirror angles.

## Level design check - the shortcut audit (tests/test_laser.cpp, test 12)

- **Brute force over a small space:** each mirror has 72 possible angles (5 degree steps), so two mirrors give 72 x 72 = 5,184 combinations; tracing each takes microseconds, so every combination can be tested.
- **What it found:** in Level 1 mirror A alone at -160 degrees reaches the sensor (the beam passes south of the pillar), so 72 of the 73 solutions skip mirror B.
- **Why the pillar does not stop it:** the pillar only blocks the straight line along z = 3; a diagonal beam passes beside it.
- **How it is handled:** Level 1 is marked as accepted (`requireAllMirrors = false`); new levels must pass the audit automatically.

## Level 2, step L2-1 - Beam splitter and the ray stack (src/core/laser.cpp)

- **Why a stack:** a splitter makes two beams from one, so there are two rays to follow. We keep a stack of rays still to trace, pop one, trace it to its nearest hit and push the new rays it creates. This is a depth-first walk over a tree of beam pieces.
- **Splitter maths:** it works from both sides, so we use the normal that faces the incoming beam, `n' = n` if `d . n < 0` else `-n`. The reflected branch is `r = d - 2(d . n')n'`, the transmitted branch simply continues with `d`. Each branch has half the intensity (energy is shared; partial reflection).
- **Why two caps:** the bounce cap (depth) stops reflection loops; the segment cap (32) stops the exponential growth of branches. Two facing splitters would otherwise create more and more beams.
- **Several sensors:** each ray that reaches a sensor sets that sensor's flag, so both branches can light two nodes together.
- **Searching a puzzle exhaustively:** each mirror has 72 angles x 21 rail positions = 1,512 poses. The two branches are independent, so we search each mirror alone (about 3,000 traces) and combine only the successful poses, instead of 1,512^2 = 2.3 million combinations.
- **"An unused mirror can never help the beam":** a mirror that no ray hits has no effect, and a mirror that is hit only changes the beam. So if no single mirror can light both nodes, no pose of the other mirror can create a shortcut either.
- **Rails:** the position is a linear interpolation `P = A + (B - A) x step / steps` along the rail; the step is clamped to 0 .. 20.

## Level 2, step L2-2 - Sliding mirrors and the turret (src/game/game.cpp, src/gfx/props.cpp)

- **Linear interpolation:** a mirror on a rail is at `P = A + (B - A) x t`, with `t = step / 20`. One slide step is 1/20 of the rail.
- **Turret easing:** each frame `aim += clamp(diff, -step, +step)` with `step = 40 deg/s x dt` and `diff = wrapYawDeg(target - aim)`. Using the wrapped difference makes it turn the short way and the clamp stops it exactly at the target without overshoot. Because it uses `dt`, the speed is the same at any frame rate.
- **Object hierarchy:** turret = fixed base, then a head transformed by `translate(up)`, `rotate(-aim)`. Rotating the head does not move the base. The sign: `glRotatef(theta, 0,1,0)` maps +X to `(cos theta, 0, -sin theta)`, our beam direction is `(cos a, 0, sin a)`, so `theta = -a`.
- **Collision check for sliding:** circle against box (closest point of the box to the circle centre) for the player, box against box (overlap on both axes) for stands; a move that would overlap is simply refused.
- **Transparency:** the splitter's pane is drawn last with `alpha = 0.22` and `glDepthMask(GL_FALSE)`: it blends with what is behind it, and since it does not write depth it cannot wrongly hide the beam or anything drawn after it. Translucent objects must be drawn after the opaque ones.
- **Same sensor code on four walls:** the sensor is modelled once, on an east wall, and rotated by 0, 90, 180 or -90 degrees about the vertical axis to sit on the other walls.

## Level 2, step L2-3 - Case flow and the terminal question (src/game/game.cpp, src/core/question.cpp)

- **A state machine per case:** CaseIntro, Question, Playing, CaseClear, then the next case; after the third the existing door states. Each frame `update` moves to the next state when its condition holds (answer correct, hold time reached, timer elapsed).
- **Debouncing with a hold time:** the case clears only after BOTH nodes stay lit for 0.5 s; the timer resets when the beam leaves a node. Without it, a beam sweeping across a node while the turret swings would clear the case by accident.
- **Question from the real geometry:** incidence = acos(|d . n|), where d is the beam direction (cos a, sin a) in the XZ plane and n the splitter normal. For aim 0 and splitter yaw 45 degrees: |d . n| = 0.707, so 45 degrees. The absolute value is used because the splitter works from both sides.
- **Believable wrong answers:** 90 - i (the complement), 2i (double), i/2 (half) and 180 - i (the supplement) are the mistakes a student makes if they mix up the law of reflection with angles to the surface or with the angle between the beams.
- **Repeatable pseudo-randomness:** a hash of the case number picks the distractors and where the correct option is shown; same input, same question.
- **Level select:** two rectangles on the title screen; a click is converted from window pixels to framebuffer pixels (the framebuffer can be larger than the window on a scaled display) and tested against the rectangles (point in rectangle).
- **Game logic stays separate from OpenGL:** the whole flow (including the terminal and the question) is in `game/` and `core/`, so a full play-through of both levels is a unit test.

## Level 2, step L2-4 - Dressing the room (src/gfx/props.cpp, tests/test_layout.cpp)

- **Props as data with a flag:** whether a prop blocks the laser is data (`blocksLaser`), so the same solver and tests work with the furniture in place. A tall rack stops the beam, a low optical table does not.
- **Pseudo-random but repeatable LEDs:** an integer hash of the LED's index gives its colour, blink rate and phase; `sin(time x rate + phase) > threshold` makes it blink. The same index always gives the same pattern.
- **Text in 3D:** a bitmap font produces flat quads; scale them to metres, flip y (the font's y grows downward), and rotate to face the viewer. Lighting is off so the text glows.
- **Flood fill (breadth-first search) on a grid:** cut the floor into cells, mark the cells where the player circle fits, then spread from the spawn cell to its neighbours with a queue. Whatever is not reached cannot be walked to. A finer grid finds narrow gaps that a coarse grid misses (10 cm missed the 0.1 m slack in Level 1).
- **Clearance:** two obstacles leave room for a circle of radius r only if the gap between them is more than 2r. Level 1's pillar and alcove leave a gap of 0.5 m against a 0.6 m wide player, so the exit is reachable only through a diagonal squeeze.
- **One batch for many small shapes:** the optical table's hole grid is a single `glBegin(GL_QUADS)` with hundreds of tiny squares instead of hundreds of separate objects.

## Level 2, step L2-5 - Tuning and play-testing (tests/test_level2.cpp part D, tests/test_game.cpp)

- **Measuring "fiddly" instead of guessing.** For each case the test finds the pair of mirror poses that lights both nodes with the fewest key presses from the case's start state (turn presses = angle difference / 5 degrees, slide presses = difference in rail steps). It also counts how many neighbouring poses (within one turn step and one slide step) still work: that is the forgiveness.
- **Numbers found:** fewest presses 20 / 12 / 11 for cases 1 / 2 / 3; an informed player needs roughly 25 s per case; 2 to 4 neighbouring poses around each solution also work, so the player never has to hit one single pixel-perfect pose.
- **Tuning order from the plan** (only used if a case is too hard): first move the node closer or raise its radius to 0.5, then allow 2.5 degree steps, only then change the case angles. None was needed.
- **Honest limit:** the time is an estimate from key-repeat rates, not a measurement of a human. The real check is the student's own play-through.
- **Three play-throughs as a test:** one Game object is played three times in a row (plain; wrong answer + R in the middle + pause; plain again) to prove nothing is left over from a previous run (case number, laser, solved flag, mirror poses).

## Physics upgrade - terminal questions and help (src/core/question.cpp, src/ui/screens.cpp)

- **One question type per case, stored in the case data** (`LevelCase::questionType`), so reordering cases never mixes them up. Every number is computed: the incidence angle comes from `acos(|d . n|)` of the real beam and splitter.
- **Type 1, angle between beams:** the question gives the angle to the SURFACE, s = 90 - i; the incoming and reflected beams are 2i apart (case 1: i = 45, answer 90 deg).
- **Type 2, half-angle rule:** turning a mirror by x turns the reflected beam by 2x, so when the laser aim swings by a, the mirror turns a/2 (case 2: 10 deg swing, 5 deg turn). A test proves the stored solutions of case 2 differ from case 1 by exactly 5 deg.
- **Type 3, cascaded split:** each 50/50 splitter halves the power, two in a row leave P/4 (10 mW -> 2.5 mW).
- **Exact numbers:** options are stored as integers in hundredths of the unit (2.5 mW = 250) so they can be compared for equality; they are printed with as few decimals as needed, the same for all three.
- **Same shuffle as before:** a seeded hash decides which wrong answers appear and where the right one is, so a case always gives the same question.
- **Help screen:** a short controls list and one-line physics facts; the splitter, rails and node lines appear only when Level 2 is loaded.

## Explanation window (src/core/explanation.cpp, Game::dismissExplanation)

- **Why:** a player can solve a puzzle by trial and error. The window turns the solution into teaching: it shows the player's own mirror angles and the beam's real angles of arrival and departure, so incidence = reflection can be seen in their own numbers.
- **Real numbers:** built from the beam hit list of the laser trace at the moment of the solve (`MirrorHit`: incidence and reflection angle from the mirror normal), plus each mirror's yaw and rail step. Nothing is typed in. The beam turn is 180 - 2 x incidence.
- **State machine:** a new state `Explain`. Level 1 and the last Level 2 case go Solved -> Explain -> DoorOpening; other cases go CaseClear -> Explain -> next case. While it is open nothing moves (no mirror turning, no pause, no reset). The solution is copied when the solve happens, so turning a mirror during the short beat afterwards does not change what is shown.
- **Reset after each case:** closing the window calls `selectCase(next)`: the mirrors go to the next case's own start poses and the laser stays off until the terminal question is answered, so the beam never starts out on a mirror.
- **Other solutions:** the solver found several working poses in both levels (Level 1: 73 combinations, Level 2: 81 / 144 / 55 pairs); the window says so.
