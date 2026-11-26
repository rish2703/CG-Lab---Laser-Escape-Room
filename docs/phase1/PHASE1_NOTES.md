# Phase 1 notes (presentation material)

Everything here comes from what is built so far (Steps 0 to 10). Use the same wording in the PPT, the report and the poster.

Files in this folder:
- `architecture.svg` - software architecture diagram (insert into PowerPoint with Insert > Pictures)
- `laser_flowchart.svg` - flowchart of the laser tracing algorithm
- this file - slide-by-slide content, 5 minute demo script, screenshot checklist

## Problem statement and application (CO4)

**Problem:** school students find optics abstract. The law of reflection (angle of incidence = angle of reflection) is usually shown as a line drawing in a textbook.
**Our solution:** *Laser Escape Room*, an interactive 3D optics trainer delivered as an escape-room puzzle. The student stands inside a dark lab, aims at a mirror and turns it, and sees the laser bounce around a pillar to a sensor. Learning happens by doing.
**Real-world uses of the same principle:** periscopes, laser security alarms, solar mirror concentrators, optical/laser communication.
**Story:** *"The lab's power has failed. Redirect the emergency laser to the sensor to restore power and unlock the exit."*

## 3 I's mapping slide

| I | What the project does | Where to see it |
|---|---|---|
| Immersive | First-person view inside a dark room, flashlight, walls and objects you cannot walk through, lab props, ceiling fan and warning beacon | WASD and mouse look, F toggles the flashlight |
| Interactive | Aim at a mirror, turn it with Q / E, the laser updates live, the sensor reacts | Crosshair turns green over a mirror, beam follows instantly |
| Imaginative | Escape-room story: restore the lab's power; optics taught through play | Title story line, red beacon on the control panel |

## Suggested Phase 1 slides

1. **Title:** Laser Escape Room: an immersive 3D optics puzzle in OpenGL. Name, USN, guide, course CS373IA.
2. **Introduction and problem:** optics is abstract for school students; games make it concrete.
3. **Objectives:** first-person 3D lab; live laser with mirror reflection; interactive mirrors; lighting; later a complete game with sound.
4. **Existing systems:** typical simulators are 2D diagrams; escape-room games rarely teach the physics. (Add 2 or 3 real references you have looked at.)
5. **Methodology and architecture:** show `architecture.svg`. Pure logic (`core/`) has no OpenGL and is unit tested; drawing is separate (`gfx/`).
6. **Tools:** C++17, OpenGL fixed-function pipeline, GLFW, CMake, Git; stb_easy_font; miniaudio planned for Phase 2.
7. **3 I's mapping:** the table above.
8. **3D modelling:** room, pillar, mirrors with frame and stand, emitter, sensor, door and alcove, desk with monitor, crates, pipes, control panel, ceiling fan, warning beacon. All built from boxes, cylinders, discs and domes in code.
9. **3D transformations and animation:** `glTranslatef` / `glRotatef` / `glPushMatrix` for objects; mirror rotation (Q / E); nested transformations for the ceiling fan (rod, motor, hub, 4 tilted blades) and the beacon; pulsing beam and sensor glow.
10. **Viewing pipeline:** our own `glFrustum` perspective and `lookAt` matrix; depth buffer for visible-surface detection.
11. **Lighting:** dim ambient, flashlight spotlight (cutoff 22 degrees, exponent 12, attenuation), room light fading in; why walls are subdivided (per-vertex lighting).
12. **Laser algorithm:** show `laser_flowchart.svg`. Reflection `r = d - 2(d.n)n`; ray-segment, slab and ray-circle tests; `ignore` index; bounce cap.
13. **Interaction and collision:** picking a mirror by transforming the ray into the mirror's local frame; circle-vs-box collision with wall sliding.
14. **Testing:** 4 unit-test programs run with ctest: reflection maths, sensor hit, obstacle blocking, level solvability (the level is solved by its solution angles and is not solved at the start), collision, picking, camera conventions.
15. **Syllabus / CO mapping:** Unit II events (keyboard, mouse callbacks); Unit IV 3D transformations, viewing pipeline, depth buffer, lighting; Unit V modelling, object hierarchies, collision detection. CO4: real-world application as an optics trainer.
16. **Work completed in Phase 1:** Steps 0 to 10 (list below).
17. **Challenges and how they were solved:** order of transformations; per-vertex lighting making the flashlight blocky (fix: subdivide walls); beam drawn as billboards because wide GL lines are unreliable; false re-hit of the mirror the beam just left (`ignore` index).
18. **Plan for Phase 2:** door and win logic, ending screen, animation polish, sound effects, HUD and title screen, final testing, report.
19. **Conclusion.**
20. **References:** OpenGL Programming Guide (Red Book), GLFW documentation, course text and lab manual, miniaudio and stb headers (see `CREDITS.md`).

## Work completed in Phase 1

| Step | Result |
|---|---|
| 0, 1 | Toolchain check, project skeleton, CMake with GLFW, smoke test |
| 2 | Laser tracing (`traceLaser`), collision helpers, Level 1 data, unit tests |
| 3 | Own perspective and lookAt matrices; box, grid, cylinder, disc, ring, dome with normals |
| 4 | First-person camera, mouse look, WASD |
| 5 | Room, pillar, alcove, door; circle-vs-box collision with sliding |
| 6 | Ambient light, flashlight spotlight, room light with fade |
| 7 | Mirrors, emitter, sensor, lab dressing (desk, crates, pipes, console, fan, beacon) |
| 8 | Live beam as glowing billboards, glows, HUD text, F3 overlay, F4 debug drawing |
| 9 | Aiming at mirrors, Q / E rotation with hold-to-repeat, highlight, crosshair |
| 10 | Integration check, clean-clone build, Phase 1 material, tag `phase1` |

## 5 minute demo script

1. Start the game (`build\Release\laser_escape.exe`). Say: dark lab, power failed, only a flashlight. Turn around slowly; show the lab props. Press **F** to switch the flashlight off and on.
2. Walk into a wall and slide along it; try to walk into the pillar (collision).
3. Look at the emitter on the west wall: the red beam stops at the first mirror (its back faces the beam, so it is absorbed).
4. Press **F3** and point out the numbers (segments, mirror hits, incidence = reflection angle).
5. Aim at the first mirror (yellow frame, green crosshair) and press **E** until it reads -135 degrees. Press **F4** to show the normal and hit points matching the beam.
6. Aim at the second mirror and press **Q** until it reads 45 degrees. The beam reaches the sensor: green ring and glow.
7. Press **L** to show the room light fading in. Say what comes in Phase 2: the door opens, the beacon turns green, you walk out, sound.
8. Optional: **R** resets the mirrors; show `ctest` passing in a terminal.

Practise steps 5 and 6 beforehand: 33 presses of E and 15 presses of Q (holding the key repeats).

## Screenshot checklist (take with the Windows Snipping Tool, Win + Shift + S)

- [ ] Room overview with the room light on (press L), pillar visible
- [ ] Dark room with only the flashlight circle
- [ ] Emitter with glowing red lens, and a close-up of a mirror
- [ ] Sensor ring dim, then bright green with the beam reaching it
- [ ] Beam bouncing: emitter, mirror 1, mirror 2, sensor (F4 on in a second shot)
- [ ] Targeted mirror (yellow frame, green crosshair, hint text)
- [ ] F3 overlay showing incidence and reflection angles
- [ ] Desk with monitor, crates, control panel with beacon, ceiling fan, pipes
- [ ] Terminal showing `ctest` with all tests passed
- [ ] A short screen recording of the full solve (Win + G opens the Xbox Game Bar recorder) as a backup video

## Things to say if asked

- Why fixed-function OpenGL and no shaders? It is the syllabus style (`glBegin`, `glRotatef`, `glLight`), and it keeps every line explainable.
- Why does being one 5 degree step off miss? A reflection doubles an angle error, so the beam is 10 degrees off and misses the next mirror or the sensor 6 to 7 m away.
- Which parts are ours? All game code, the maths, models and sounds. Libraries: GLFW (window, input), stb_easy_font (text), miniaudio (sound, Phase 2).
