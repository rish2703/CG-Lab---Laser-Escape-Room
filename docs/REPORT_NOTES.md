# Report notes

Raw material for the project report and presentations.

## Tools and environment (for the "Tools" section)

- Windows 11, NVIDIA GeForce GTX 1650 laptop GPU
- C++17, Microsoft Visual C++ (VS 2026 Build Tools), CMake 4.3, Git
- Libraries: GLFW 3.4, miniaudio 0.11.26, stb_easy_font 1.2 (see `CREDITS.md`)

## Testing results

- Step 2 unit tests (`ctest`, Release): 8/8 pass - reflection at 45°, back-face absorption, wall stop, obstacle block, sensor hit/miss, two-mirror chain, bounce cap, level solvability. Put the ctest output in the "Testing and results" chapter.

## Algorithms for the design chapter

- Laser tracing flowchart: PLAN.md section 9.4 (nearest-hit loop with reflection `r = d − 2(d·n)n`).

## Screenshots to take

- [ ] Step 1: smoke-test window with the spinning triangle (optional, shows the toolchain works)
- [ ] Step 3: test scene with lit cube, cylinder and disc (shows own perspective/lookAt + depth buffer)
- [ ] Step 4: first-person view of the test world (shows camera, mouse look)
- Tests: Step 4 adds `test_camera` (convention checks: yaw 0 = north, yaw 90 = east, pitch clamp, diagonal speed). `ctest` now runs 2 test programs, both pass.
- [ ] Step 5: Level 1 room from the spawn point, and from the alcove side (room, pillar, door, mirror stand placeholders)
- Tests: Step 5 adds `test_collision` (push-out, corner, slide, room limits, pillar, closed door, open door, mirror stand) and test 9 in `test_laser` (incidence = reflection). `ctest` runs 3 test programs, all pass.
- Application framing (CO4): interactive optics trainer for school students; problem: optics feels abstract; solution: hands-on 3D reflection puzzle. Use identical wording in report, PPT and poster.
- [ ] Step 6: dark room lit only by the flashlight cone (floor and wall); same view with the room light on (press L)
- [ ] Step 7: close-ups for the "3D modelling" slide: mirror with frame/stand, emitter with glowing lens, sensor ring, desk+monitor, crates, control panel+beacon, ceiling fan, pipes
- Tests: test 10 (props clear of the solution beam) added; 3 test programs, all pass.
- [ ] Step 8: screenshots of the beam: leaving the emitter, bouncing off mirror A, reaching the sensor (green glow); same view with F4 debug drawing; F3 overlay
- Tests: test 11 (yaw wrapping) added.
- [ ] Step 9: screenshots of a targeted mirror (yellow frame, green crosshair, hint) and the beam before/after turning it
- Tests: new `test_interaction` (3D ray-box, mirror picking at several yaws, targeting nearest/range/occlusion, hold-to-repeat at 60 and 30 fps). `ctest` runs 4 test programs, all pass.
- Phase 1 diagrams: `docs/phase1/architecture.svg` (system design chapter) and `docs/phase1/laser_flowchart.svg` (algorithm section). Slide content and demo script: `docs/phase1/PHASE1_NOTES.md`.
- Clean-clone check (Step 10): fresh `git clone`, `cmake` configure, Release build, 4/4 test programs pass, game starts. Mention in the testing chapter.
- The detailed technical write-up of everything built so far is in `docs/IMPLEMENTATION_REPORT.md` (use it as the main source for the report chapters).
- [ ] Step 11: screenshots of the title screen, the door half open with the room lighting up, the ending screen, and the paused screen
- Tests: new `test_game`; `ctest` now runs 5 test programs, all pass. Details in `docs/IMPLEMENTATION_REPORT.md` section 16.1.
- [ ] Step 12: screenshots of the sparks at a mirror hit, the green shower at the sensor, and the solve sequence in 3 frames (sensor glow with green beacon, door half open, room lit). A short video of the start-up flicker is a good demo item.
- Tests: new `test_effects` and flicker tests in `test_game`; `ctest` runs 6 test programs, all pass. Details in `docs/IMPLEMENTATION_REPORT.md` section 16.2.
- Step 13 (sound): table of the five sounds and where they trigger is in `docs/IMPLEMENTATION_REPORT.md` section 16.3. Screenshot idea: the terminal line `audio: ready (...)` and the output of `python tools/check_sounds.py` for the testing chapter. A waveform plot of one loop (for example with Audacity) makes a good figure for the sound section.
- [ ] Step 14 screenshots: title screen, help overlay, the physics readout panel with the diagram (best figure for the application section), the "Close!" coaching line, the paused screen, and the ending screen with the real-world uses.
- The CO4 application argument (optics trainer, live law of reflection, real-world line) is written up in `docs/IMPLEMENTATION_REPORT.md` section 16.4.
- Testing chapter: the shortcut audit result (73 of 5184 combinations solve Level 1, 72 skip a mirror) is a good example of testing level design, not only code. Details in `docs/IMPLEMENTATION_REPORT.md` section 16.5.
- Level 2 solver results table (cases 1 to 3: 9 / 8 / 11 and 9 / 18 / 5 single-branch solutions, 81 / 144 / 55 combined) and the shortcut audit are written up in `docs/IMPLEMENTATION_REPORT.md` section 17.1. Good for the testing chapter: level design verified by exhaustive search.
- Tests: new `test_level2` (splitter unit tests A1 to A9, solver, audit); `ctest` runs 7 test programs, all pass.
- [ ] L2-2 screenshots (start the game with `--level2`): the turret with its beam, the translucent beam splitter with two beams, a rail mirror with its carriage, rail and tick marks, the HUD hint "Q / E: turn  Z / C: slide", and case 1 solved with both nodes green. Details in `docs/IMPLEMENTATION_REPORT.md` section 17.2.
- Tests: `ctest` runs 7 test programs, all pass (new checks in `test_collision`, `test_interaction`, `test_game`).
- [ ] L2-3 screenshots: the title screen with the two level buttons, the terminal with its prompt, the question overlay (and the wrong-answer message), the Level 2 HUD with Node A lit, a case cleared, and the turret in two different cases. Details in `docs/IMPLEMENTATION_REPORT.md` section 17.3.
- Good report material: the reflection question is the teaching moment of Level 2 (law of reflection applied before the laser is powered); the 0.5 s hold time as a debounce; a full play-through of both levels as an automated test.
- [ ] L2-4 screenshots: the rack row with blinking LEDs, the racks flashing green after a cleared case, the workbench with monitors, the optical table, the status panel showing NO POWER and then POWER ON (Level 1 and Level 2). Details in `docs/IMPLEMENTATION_REPORT.md` section 17.4.
- Good for the testing chapter: the layout test (flood fill on a 5 cm grid) and how it exposed a tight squeeze in Level 1 that a coarser grid could not even see.
- Tests: `ctest` runs 8 test programs (new: `test_layout`), all pass.
- Design iteration worth a line in the report: automated layout testing found that Level 1's pillar left only a 0.5 m gap (player 0.6 m wide); the pillar was made 0.6 m deep (PLAN.md: 1 m) and the test now confirms a comfortable path.

## Level 2 screenshots to take (consolidated)

- [ ] Level 2 from the spawn point: network lab, turret, rails, racks
- [ ] Terminal question screen (case 1, 45 degrees) and the wrong-answer message
- [ ] Beam splitter with the beam splitting in two (one beam to each mirror)
- [ ] Case 1 solved: both nodes lit, hold bar full
- [ ] Case-clear flash (green LEDs) and case 2 / case 3 start states
- [ ] Level 2 status panel NO POWER and POWER ON
- [ ] Ending screen
- [ ] Test output: `ctest` 8/8 and the printed effort numbers of `level2_tests` (20 / 12 / 11 key presses)
