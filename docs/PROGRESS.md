# Progress

**Current step:** L2-2 - Sliding mirrors and the turret (done, waiting for the student to confirm)
**Next step:** L2-3 - Case flow and terminal (see LEVEL2_PLAN.md). Order of work: L2-1..L2-5, then PLAN.md Step 15 (polish both levels), then Step 16 (docs).

## Machine

- Windows 11, NVIDIA GeForce GTX 1650 + Intel UHD (laptop, two GPUs)
- Visual Studio 2026 Build Tools (MSVC 19.51), CMake 4.3.3, Git 2.49, Python 3.11.9
- Project lives in `C:\Users\rishi\dev\laser-escape-room` (moved out of OneDrive so builds are not synced/locked)

## Decisions

- VS 2026 Build Tools are used instead of the 2022 version named in the plan (already installed, works the same).
- Dual-GPU laptop: the game runs on the **Intel UHD GPU** (OpenGL 4.6). The student says the NVIDIA GPU does not work on this machine, so we do not request it (no `NvOptimusEnablement` export).
- Git push is postponed to the end of the project; the GitHub account for it is `rish2703`. No remote exists yet.
- `Vec2.y` holds the **world Z** coordinate (laser maths is 2D in XZ). Helpers `toXZ` / `fromXZ` convert.
- The 2D ray helpers (`raySegment`, `raySlab2D`, `rayCircle`) live in `core/collision.cpp`; `cross2` lives in `vec.h`.
- Level data keeps the **start** yaw in `Level::mirrors[i].yawDeg` and the solution in `Level::solutionYawDeg`. The game will copy the mirrors; "reset" = copy them again.
- `laserBlockers(level, doorClosed)` = obstacles + the door panel while closed.
- Alcove side walls are 0.1 m thick: x in [-1.1, -1.0] and [1.0, 1.1], z in [4.0, 5.0]. Door panel is 2.4 m tall.

- The student does not want viva questions after each step; remind them at the end of the project (Step 16) and offer viva practice then.
- `gfx/gl.h` is the one place that includes the OpenGL header (windows.h first on Windows).
- `drawGridQuad(origin, u, v, nu, nv, normal)`: corners origin, +u, +u+v, +v; pick u, v so that u x v points along the normal (counter-clockwise seen from the front).
- `drawCylinder` stands on y = 0 along +Y; `drawDisc` lies in XZ facing +Y. Use transforms to place/orient them.
- Step 3 `main.cpp` has a temporary directional test light; Step 6 replaces it with the flashlight and room light.

- Camera lives in `game/camera.cpp` (no OpenGL, own test `tests/test_camera.cpp`). Eye height 1.6, speed 3 m/s, mouse sensitivity 0.0022 rad/pixel (change in `camera.h` if too fast/slow).
- Mouse: Esc frees the mouse, second Esc quits, left click captures again. First mouse event after capture is ignored; raw motion is used when supported.
- Step 4 `main.cpp` is still a test world (20 m checkerboard + coloured landmark boxes); the window title shows pos/yaw/pitch. No collision yet (Step 5).
- Commit messages: short plain lowercase one-liners, no co-author trailer (student's choice).

- PLAN.md was updated by the student (2026-11-26): the project is framed as an **interactive optics trainer for school students** (course outcome CO4, real-world application). Step 14 gets an "application layer": physics readout (incidence = reflection angle), title/ending lines about real-world uses, "Law of reflection" in the H help. Use the same wording in PPT, report and poster.
- Because of that, `traceLaser` has an optional last parameter `std::vector<MirrorHit>* hits` (mirror index, point, incoming dir, normal, incidenceDeg, reflectionDeg). Existing calls are unchanged. Test 9 covers it.
- Player collision: `resolveCircleBox` / `resolvePlayer` in `core/collision.cpp` (radius 0.3, 3 passes, then clamp to room). `playerBlockers(level, mirrors, doorOpenAmount)` = obstacles + door while openAmount <= 0.9 + a 0.8 x 0.8 m box per mirror.
- `gfx/props.cpp`: `drawRoomShell` (0.5 m cells), `drawObstacles`, `drawDoor` (slides up by openAmount), `drawMirrorPlaceholder` (replaced in Step 7).
- Lighting lives in `gfx/lighting.cpp`: `lightingInit()` once, `lightingUpdate(eye, forward, flashlightOn, roomLight, flashlightPower)` every frame right after `applyLookAt`. LIGHT0 = flashlight (cutoff 22, exponent 12, attenuation 1/0.05/0.02), LIGHT1 = ceiling room light at (0, 2.8, 0), off until solved. `roomLightLevel(progress)` = smoothstep. `flashlightPower` (0..1) is there for the Step 12 start-up flicker.
- TEMPORARY test key L fades the room light on/off in `main.cpp`; Step 11 replaces it with the real solve trigger.

- Lab furniture is data: `Level::props` (`Prop{kind, box}`: Desk, Crate, ControlPanel). It blocks the player (in `playerBlockers`) but never the laser. Test 10 checks that no prop is within 0.15 m of the solution beam. Pipes, ceiling fan (at x = -1.5, z = 0, away from the ceiling lamp), beacon and exit markers are decoration with no collision.
- `gfx/props.cpp` now has `drawMirror(mirror, targeted)`, `drawEmitter`, `drawSensor(sensor, lit, time)`, `drawLabProps(level, solved, time)`. The Step 5 mirror placeholder is gone. Glowing parts use `beginEmissive/endEmissive` (lighting off, state restored with glPushAttrib/glPopAttrib).
- Fan and beacon already spin (driven by `time`); Step 12 only adds the solve sequence (beacon turns green via the `solved` flag, door slide, light fade).
- `main.cpp` still passes `solved = false` and `lit = false`; Steps 8 and 11 feed the real values.

- Beam rendering: `gfx/laser_render.cpp` `drawLaser(emitter, segments, hits, sensorHit, eye, time)`: camera-facing quads, additive blending (SRC_ALPHA, ONE), depth test on, depth writes off, two passes (glow w=0.06 a=0.25, core w=0.012) plus radial glow spots at the lens, each mirror hit and the end of the beam (big green-white on the sensor).
- `traceLaser` runs EVERY frame in `main.cpp` on `app.mirrors` (a working copy of the level's mirrors; R resets it). The door blocks the beam while `doorOpenAmount < 0.5`.
- HUD text helper `ui/hud.cpp` (hudBegin/hudText/hudEnd, stb_easy_font). F3 = debug text, F4 = debug drawing (`gfx/debug_draw.cpp`: collision boxes cyan, mirror normals yellow, beam segments green, hit points red).
- Temporary Z/X/C/V mirror keys from Step 8 are GONE. Only the temporary L (room light fade) key remains until Step 11.
- Aiming: `rayMirror` (core/collision.cpp) moves the ray into the mirror's local frame and does a 3D slab test against a 1.2 x 1.6 x 0.3 box; `findTargetedMirror` (game/interaction.cpp) returns the nearest mirror within 3 m not hidden by the pillar, alcove walls or closed door (3D, so low furniture does not hide a mirror). Targeted mirror: yellow frame + green crosshair + hint text.
- Rotation: Q = +5 deg (counter-clockwise seen from above), E = -5 deg (clockwise), one step on the key press (key callback) and `HoldRepeat` adds 12 steps/s after a 0.25 s delay. Yaw wraps into (-180, 180]. R resets the mirrors.
- Solving by hand (start 30/-30): mirror A (north-west one at z = 3) needs -165 deg = 33 presses of E to reach -135; mirror B needs +75 deg = 15 presses of Q to reach 45. Only the exact solution angles reach the sensor (an error of one step already misses), which is intended.
- Crosshair and the targeting hint are in `ui/hud.cpp` (`hudCrosshair`, `hudTextCentered`); the final HUD (help overlay, pause, title/ending screens) is Step 14.
- `wrapYawDeg()` is in `core/types.h` (test 11). Sensor glows when hit, but there is no latch yet (Step 11).

- Step 10 fixes: the drawn beam now runs on to the sensor face (the trace still stops at the 0.4 m hit circle, tests unchanged; `drawLaser` got a `sensorPos` argument); a minimised window skips drawing instead of building an invalid projection.
- Phase 1 material is in `docs/phase1/` (architecture.svg, laser_flowchart.svg, PHASE1_NOTES.md with slides, demo script, screenshot checklist). The student still has to take the screenshots and record the backup video.
- Tag `phase1` is local; the student pushes it with `git push origin phase1` when ready.

- Game logic is `game/game.cpp` (class `Game`, no OpenGL, tests in `tests/test_game.cpp`): states Title, Playing, Solved (0.8 s beat), DoorOpening (2 s, smoothstep), DoorOpen, LevelComplete. The sensor LATCHES (`solved()`), the door lifts by its own height and stops blocking the player at openAmount > 0.9, the room light fades in over the same 2 s (`roomLight()`), walking into `exitZone` loads the next level or shows the ending. `update()` traces the laser, so `beam()`, `hits()` and `sensorHitNow()` come from the game. `GameEvents` (solved, doorOpening, levelLoaded, levelComplete) are returned by `update()` for logs now and sounds in Step 13.
- Level loading is data-driven (`loadLevel(index)` over `allLevels()`): adding Level 2 needs data only. Not unit tested with a second level because only one exists.
- `worldTime()` stops while paused, so pausing also freezes the fan, beacon and beam pulse. Paused: no walking, looking, aiming or mirror turning.
- Controls now: Enter or click starts, P pause, R reset the level (also from pause), Enter at the ending plays again. The temporary L key is GONE. Title and ending screens and the status/hint line are minimal versions made with `hudDim` and `hudParagraph`; Step 14 polishes them (story paragraph, optics readout, real-world line, help overlay).
- Because the title screen shows first, the mouse starts free and is captured on start.
- The open door's top rises above the ceiling plane and is hidden by it; it looks like a raised portcullis. Revisit in Step 12 if it looks wrong.

- Step 12 added only what was still missing; the rest of its list already existed: door slide with easing and room-light fade (Step 11), spinning fan and beacon that turns green (Steps 7 and 11), pulsing beam and sensor glow (Step 8).
- New `core/effects.h/.cpp` (pure functions of time, tests in `tests/test_effects.cpp`): `flickerPower(t)` (start-up emergency flicker, 1.4 s, 16 slots per second, dips to 5..35 %, rarer over time, blends back to 1 in the last 0.25 s) and `sparkAt(origin, normal, seed, k, time)` (8 sparks per hit, ~0.6 s life, fly off along the mirror normal with spread, small gravity, shrink and fade). No particle system: sparks are recomputed from time every frame.
- `Game::flashlightPower()` = `flickerPower(levelClock)`; the clock restarts on every level load and on R, stops while paused, and the title screen is always 1. `lightingUpdate` already had the power parameter.
- `drawLaser` draws sparks at every mirror hit (warm white, seed = mirror index so they stay stable) and a green shower at the sensor face while the beam touches it.

- Audio: `tools/gen_sounds.py` writes 5 WAVs into `assets/sounds/` (22,050 Hz mono 16-bit; ambient 4 s and laser_hum 2 s are seamless loops with whole numbers of cycles; mirror_click, door_slide, success_chime are one-shots). `tools/check_sounds.py` verifies format, length, loudness, loop joins and quiet ends. The WAVs are COMMITTED so a clean clone needs no Python.
- `audio/audio.cpp` wraps miniaudio (the only file with MINIAUDIO_IMPLEMENTATION; MA_NO_ENCODING, MA_NO_GENERATION, MA_NO_FLAC, MA_NO_MP3; warnings silenced with a pragma around the include). API: `audioInit`, `audioShutdown`, `audioAvailable`, `audioPlay(Sfx)`, `audioSetLaserHum(bool)`. One-shots keep a pool of 4 decoded copies each (round robin) so quick repeats overlap. The sound folder is found next to the exe (`assets/sounds`, copied by CMake), then `../../assets/sounds`, then `assets/sounds` in the working directory. No device or no files: one console line and the game runs silently (both checked).
- Hooks in `main.cpp`: mirror click on every successful 5 degree step, success chime on `ev.solved` and `ev.levelComplete`, door slide on `ev.doorOpening`, laser hum while `interactive && !paused` (set every frame; only started or stopped when the value changes, so loops never stack), ambient from `audioInit` for the whole session. Volumes: ambient 0.35, laser hum 0.30, click 0.8, door 0.9, chime 0.9.
- Verified here: audio engine starts on the student's headphones, sounds are found even when the game is started from another folder, and the game runs when the assets are missing. NOT verified by ear (cannot hear): timing, loudness balance, loop smoothness; the student confirms.
- `assets/sounds/.gitkeep` was removed (the folder now has real files). A stale copy remains in `build/Release/assets/sounds`; harmless.

- `ui/screens.cpp` holds the full-screen overlays: `drawTitleScreen` (name, "An interactive optics trainer", story, 3-step how to play, start prompt), `drawPauseScreen`, `drawEndingScreen` (adds the real-world line: periscopes, laser alarms, solar mirror concentrators, optical communication), `drawHelpOverlay` (goal, controls, Law of reflection), `drawPhysicsReadout`. `uiScale(w, h)` picks a text scale 1..2 that fits the window. `main.cpp` now only decides which one to show.
- H toggles the help (also on the title screen); Esc closes the help first; while help is open the player cannot walk, look, aim or turn mirrors (world keeps running). R and P still work.
- Physics readout (CO4 application layer): shown while a mirror is under the crosshair. If the beam reflects off that mirror's front: a panel with a drawn diagram (mirror surface, dashed normal, incoming and reflected ray, two equal arcs) and "Angle of incidence = X deg / Angle of reflection = X deg" from `MirrorHit`. Otherwise: "No laser on this mirror yet. Turn it so the beam hits its front."
- Coaching line at the bottom while unsolved: no mirror bounce = level hint; one bounce = "One mirror is bouncing the beam. Use the other mirror..."; two or more bounces with the beam ending within 2.5 m of the sensor = "Close! Fine-tune the last mirror..."; otherwise "Both mirrors are bouncing the beam. Keep turning them...". Top left: "Level 1: Backup line     H = help" (hidden while F3 text is on).
- New HUD helpers in `ui/hud.cpp`: `hudTextWidth`, `hudPanel`, `hudReflectionDiagram` (uses GL line stipple for the dashed normal), `hudDim`, `hudParagraph`.
- Verification method used this step: a TEMPORARY hook (since removed) made the game save its own framebuffer to a file, so every screen was checked as an image: title, help, pause, ending, readout with and without a beam hit, coaching line. All laid out correctly at 1280 x 720. Not checked at other window sizes except through `uiScale`.
- Early in the step I tried screenshotting the window from the desktop; one capture accidentally contained another application on screen. Those images were deleted and the approach dropped in favour of the framebuffer method above.

- Level 1 shortcut (found by the student while playing, 2026-11-26): mirror A alone at -160 degrees sends the beam in a diagonal south of the pillar straight into the sensor, so mirror B is not needed. PLAN.md allowed other solutions; the student accepted it for Level 1. Audit result: 73 of 5184 angle combinations solve Level 1, 72 of them skip a mirror (A = -160 with any angle for B).
- To stop this in future levels: `Level::requireAllMirrors` (default true) and test 12 "shortcut audit" in `tests/test_laser.cpp` (all 5 degree combinations, up to 3 mirrors; fails if a solution uses fewer mirrors than the level has). Level 1 sets the flag to false with a comment. For 4 or more mirrors the audit is skipped (too many combinations): improve it before relying on it for such a level. The student will share the Level 2 plan later.

- L2-1 core changes: `traceLaser` now uses a ray stack (struct Ray {P, d, ignore, intensity, depth}); a splitter (`MirrorKind::Splitter`) works from both sides and pushes a reflected and a transmitted ray at half intensity; the beam-segment cap is `MAX_BEAM_SEGMENTS` (32); the bounce cap `maxBounces` (8) is unchanged (a chain still gives maxBounces + 1 segments). Sensors are a vector (`Level::sensors`); the old single-`Sensor&` signature is kept as an overload, so Level 1 tests were not rewritten. `LaserSegment::intensity`, `MirrorHit::splitter`, `Emitter::muzzle` (0.05 default, 0.5 for the Level 2 turret), `beamDirFromYawDeg(a)` = (cos a, 0, sin a).
- Rails: `Mirror::railA/railB/slideSteps/slideStep`, `setSlideStep(m, step)` (clamped, derives `pos`), `hasRail()`. Keys Z/C, collision on slide and drawing are L2-2.
- Level data: `LevelCase { emitterAimYawDeg, start poses, solution poses }`, `MirrorPose { yawDeg, slideStep }`, `Level::cases` (empty for Level 1), terminal data, helpers `caseCount`, `caseEmitter`, `caseMirrors(level, case, solution)`. `level2()` holds Level 2 (mirrors: 0 splitter, 1 = M1 for Node A, 2 = M2 for Node B). Level 2 is NOT in `allLevels()` on purpose: finishing Level 1 must still lead to the ending until the case flow exists (L2-3).
- `Game` now keeps `sensors_` (live hit flags) and `sensorHitNow()` means EVERY sensor is lit. `drawLaser` takes the sensors vector, handles several sensors and per-segment intensity (weaker beams dimmer, core never below 35 %), draws splitter glows bigger and cool white. Checked visually (framebuffer capture, hook removed): solved Level 1 still shows the beam running on to the sensor face with the green glow and sparks.
- Level 2 solver results (tests/test_level2.cpp, 0.1 s): every case starts unsolved; the designed solutions in `levels.cpp` light both nodes; Node A can be lit by 9 / 8 / 11 of the 1512 poses of M1 and Node B by 9 / 18 / 5 of the 1512 poses of M2 (cases 1 / 2 / 3); 81 / 144 / 55 combined pose pairs light both nodes. Reference solutions found by the search: case 1 M1 yaw -140 slide 7, M2 yaw -50 slide 11; case 2 M1 -145 slide 12, M2 -45 slide 5; case 3 M1 -135 slide 1, M2 -55 slide 17.
- Shortcut audit for Level 2 (the student's rule: every mirror must be needed): the splitter alone lights nothing, and NO single mirror lights both nodes (0 poses for M1 and for M2 in all 3 cases); with both mirrors present, every both-lit combination of a 28,224-combination coarse grid uses both mirrors. A first, stricter version ("each node only by its own mirror") failed and was replaced: it confused two things. INFORMATION (not a failure): a mirror can reach the OTHER node (M2 alone can reach Node A in 5 / 6 / 4 poses, M1 alone can reach Node B in 0 / 10 / 10 poses), so a case can also be solved with the two mirrors "swapped". Both mirrors are still needed. DECIDED by the student (2026-11-26): swapped solutions are ACCEPTED. Only skipping a mirror is forbidden, and the audit already enforces that.
- Solving by hand needs only the designed values; the table in LEVEL2_PLAN.md was a good starting point (the solver confirmed all hand-derived solutions, and the first search hit is a slightly different one).
- LEVEL2_PLAN.md is still an untracked file in the repo folder (not committed yet).

- L2-2 how to try it: `build\Release\laser_escape.exe --level2` (development switch) loads Level 2 directly. It is not in the play order yet (L2-3). Temporary keys there: 1 / 2 / 3 choose the case (mirrors go to the case's start, the turret swings to its aim). Normal start is unchanged.
- Game additions (`game/game.cpp`, tests in `tests/test_game.cpp`): `startTestLevel(level)` (index -1, so finishing it leads to the ending), `selectCase(c, snap)`, `slideMirror(index, +-steps)`, `caseIndex()`, `emitter()` (working copy), `hasTurret()`, `turretAimDeg()`, `turretTargetDeg()`. The turret eases towards its target at `TURRET_SPEED` = 40 deg/s the short way round (frozen while paused), and the laser is traced from the CURRENT aim, so the beam swings with it. R keeps the current case (`resetLevel` re-selects it with the turret snapped). A splitter cannot be turned (`turnMirror` returns false).
- Slide check (`canPlaceMirror`): the 0.8 x 0.8 m stand at the new position must not overlap obstacles, the closed door, furniture, other mirrors or the splitter, and not the player (radius 0.3 + 0.05 margin). New core helpers `circleOverlapsBox`, `boxesOverlap2D` (touching counts as not overlapping, tolerance 1e-4).
- Keys: Z / C slide the targeted rail mirror one step towards railA / railB (hold repeats about 8 steps per second; `HoldRepeat::interval` is now a member, default 1/12 for turning), plays the click sound for now (own sound in L2-3). Q / E as before. Help overlay and README list Z / C.
- Drawing (`gfx/props.cpp`): `drawRails` (dark floor bar, red end stops, a tick per step), carriage under a rail mirror (aligned with the rail, not with the mirror's turn), splitter with a teal frame and a translucent pane (`drawSplitterGlass`, called after all opaque things, blending and no depth writes), `drawTurret` (fixed pedestal; head turned by -aim, barrel and glowing lens), `drawSensor` now works on any wall (Node A north, Node B west). The turret pedestal is a `PropKind::TurretBase` collision prop. The lens glow follows the muzzle offset. HUD: hint shows "Q / E: turn (yaw) Z / C: slide (n / 20)" for rail mirrors and "Beam splitter (fixed)..." for the splitter; the physics readout also works on the splitter.
- Verified visually (framebuffer capture, hook removed): Level 2 overview, case 1 solved (two beams, both nodes lit), turret aimed at -10 degrees in case 3, rail mirror targeted with its hint and readout.
- Level 2 hint line in the HUD is still the plan's placeholder text; the real case flow (terminal, question, case intro, 0.5 s hold, door) is L2-3.

## Known issues

- The frame rate on the Intel GPU has not been measured yet (F3 shows it); check it in Step 15.
- Not verified by the student yet: window resize and fullscreen behaviour (Step 15).

## Finished steps

- Step 0: environment doctor - all tools present, nothing installed; MSVC + CMake + OpenGL test build ran.
- Step 1: skeleton, CMake + GLFW 3.4, single headers downloaded, spinning triangle on Intel UHD (OpenGL 4.6). Confirmed by the student.
- Step 2: `vec.h`, `types.h`, `collision.cpp` (ray helpers), `laser.cpp` (`traceLaser`), `levels.cpp` (Level 1), `tests/test_laser.cpp` - all 8 tests pass in Release. Confirmed by the student.
- Step 3: `gfx/view.cpp` (own perspective via glFrustum, own lookAt via glMultMatrixf), `gfx/draw.cpp` (grid quad, box, cylinder, disc with normals), orbiting lit test scene.
- Step 4: first-person camera, mouse look, WASD, camera tests (2/2 test programs pass).
- Step 5: Level 1 room (floor, ceiling, walls, pillar, alcove, door), player collision with sliding, 3 test programs pass. Also prepared `MirrorHit` info in `traceLaser` for the Step 14 physics readout.
- Step 6: ambient + flashlight + room light with fade, F toggles the flashlight, L (temporary) tests the room light.
- Step 7: proper mirrors, emitter, sensor, door bands, lab dressing (desk+monitor, crates, control panel+beacon, pipes, ceiling fan, exit markers), new draw shapes (ring, dome), test 10.
- Step 8: live laser beam rendering, mirror-hit/lens/sensor glows, HUD text, F3 overlay, F4 debug drawing, temporary mirror keys, test 11.
- Step 9: mirror targeting (picking in local space), Q/E rotation with hold-to-repeat, highlight, crosshair; new `test_interaction` (4 test programs pass).
- Step 10: integration review, beam-to-sensor fix, minimised-window guard, clean-clone build and all 4 test programs pass, Phase 1 diagrams and notes, tag `phase1`.
- Step 11: game state machine, latched sensor, door slide and light fade, exit zone, ending, reset, pause, title screen; new `test_game` (5 test programs pass).
- Step 12: start-up flashlight flicker, glow sparks at mirror hits and at the sensor, new `test_effects` and flicker tests in `test_game` (6 test programs pass).
- Step 13: generated sound effects, miniaudio audio module, sounds hooked to mirror turns, solve, door, ending; hum and ambient loops; works without an audio device.
- Step 14: help overlay, physics readout with diagram, adaptive coaching line, polished title, pause and ending screens (real-world uses), level name and help reminder; new `ui/screens.cpp`.
- Shortcut audit added (test 12 in `test_laser`), Level 1 shortcut documented and accepted; 6 test programs pass.
- L2-1: ray-stack trace with beam splitter, several sensors, rails data, Level 2 data and cases, solver and shortcut audit tests (`test_level2`, 7 test programs pass).
- L2-2: sliding rail mirrors (Z / C) with collision check, turret that swings between case aims, translucent beam splitter, rails and carriages, sensors on any wall, `--level2` development switch, new game and collision tests (7 test programs pass).
