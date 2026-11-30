// main.cpp - Step 11: the complete game loop for Level 1.
// Title screen -> play -> solve the puzzle -> door slides open and the room
// lights up -> walk into the exit -> ending screen -> play again.
//
// Keys:  WASD move, mouse look, Q / E turn the targeted mirror by 5 degrees
//        (Q counter-clockwise, E clockwise, seen from above; hold to repeat),
//        Z / C slide the targeted mirror along its rail (Level 2, hold to repeat),
//        T use the terminal (Level 2), 1 / 2 / 3 answer its question,
//        F flashlight, R reset the level, P pause,
//        F3 debug text, F4 debug drawing (normals, hit points, collision boxes),
//        Enter / click start, Esc free the mouse / quit (click captures it again).
// Level select: the title screen has a button for each level (click, or press 1 / 2). Level 1 leads on into
// Level 2. Development switch:  laser_escape.exe --level2  starts Level 2 directly, without the title screen.
// The game logic (states, door, latching) lives in game/game.cpp and has unit tests;
// this file connects the window, the input and the drawing to it.

#include "gfx/gl.h"
#include "gfx/view.h"
#include "gfx/draw.h"
#include "gfx/props.h"
#include "gfx/lighting.h"
#include "gfx/laser_render.h"
#include "gfx/debug_draw.h"
#include "ui/hud.h"
#include "ui/screens.h"
#include "audio/audio.h"
#include "game/camera.h"
#include "game/interaction.h"
#include "game/game.h"
#include "core/collision.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>

// Everything the GLFW callbacks need to share with the main loop.
struct AppState {
    Game   game;
    Camera camera;
    bool   mouseCaptured = false;
    bool   firstMouse    = true;     // ignore the first mouse event after capturing (avoids a jump)
    double lastX = 0, lastY = 0;

    bool  flashlightOn  = true;      // F toggles
    bool  showDebugText = false;     // F3
    bool  showDebugDraw = false;     // F4
    bool  fullscreen    = false;     // F11
    int   winX = 100, winY = 100, winW = 1280, winH = 720;   // window position and size to return to
    bool  showHelp      = false;     // H

    int        targetMirror = -1;    // mirror under the crosshair this frame, or -1
    HoldRepeat holdQ, holdE;         // hold-to-repeat state for the rotate keys
    HoldRepeat holdZ, holdC;         // ... and for the slide keys (about 8 steps per second)
    int        titleHover = -1;      // level button under the mouse on the title screen
};

const float MIRROR_STEP_DEG = 5.0f;  // one tap of Q / E

static void captureMouse(GLFWwindow* window, AppState& app) {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);   // hide and lock the cursor
    app.mouseCaptured = true;
    app.firstMouse = true;
}

static void releaseMouse(GLFWwindow* window, AppState& app) {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    app.mouseCaptured = false;
}

// F11: switch between the window and full screen on the primary monitor. The window's position and size are
// remembered so that leaving full screen puts it back where it was. The viewport follows the framebuffer
// size every frame, so nothing else has to change.
static void toggleFullscreen(GLFWwindow* window, AppState& app) {
    if (!app.fullscreen) {
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
        if (!mode) return;                                      // no monitor information: stay windowed
        glfwGetWindowPos(window, &app.winX, &app.winY);
        glfwGetWindowSize(window, &app.winW, &app.winH);
        glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
        app.fullscreen = true;
    } else {
        glfwSetWindowMonitor(window, nullptr, app.winX, app.winY, app.winW, app.winH, 0);
        app.fullscreen = false;
    }
    glfwSwapInterval(1);                                        // keep vsync after the mode change
    app.firstMouse = true;                                      // avoid a camera jump from the mode change
}

// Turns a mirror (if the game allows it right now) and prints the new angle.
static bool turnMirror(AppState& app, int index, float deltaDeg) {
    if (!app.game.turnMirror(index, deltaDeg)) return false;
    std::printf("mirror %d rotated to %.0f deg\n", index, app.game.mirrors()[index].yawDeg);
    audioPlay(Sfx::MirrorClick);                // a click on every 5 degree step
    return true;
}

// Slides a rail mirror one step (if the game allows it) and prints the new position.
static bool slideMirror(AppState& app, int index, int deltaSteps) {
    if (!app.game.slideMirror(index, deltaSteps)) return false;
    const Mirror& m = app.game.mirrors()[index];
    std::printf("mirror %d slid to step %d / %d\n", index, m.slideStep, m.slideSteps);
    audioPlay(Sfx::Slide);
    return true;
}

// Starts a level from the title screen (0 = Level 1, 1 = Level 2) and captures the mouse.
static void startLevel(GLFWwindow* window, AppState& app, int index) {
    app.game.startGame(index);
    captureMouse(window, app);
    std::printf("level %d started\n", index + 1);
}

// Key pressed/released (one-shot keys only; WASD is polled every frame instead).
static void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    AppState& app = *(AppState*)glfwGetWindowUserPointer(window);
    if (action != GLFW_PRESS) return;
    const GameState st = app.game.state();

    if (key == GLFW_KEY_ESCAPE) {
        if (app.showHelp)             { app.showHelp = false; return; }   // Esc closes the help first
        if (st == GameState::Question) { app.game.closeTerminal(); return; }   // ...or the terminal question
        if (st == GameState::Title)   glfwSetWindowShouldClose(window, GLFW_TRUE);
        else if (app.mouseCaptured)   releaseMouse(window, app);   // first Esc: free the mouse
        else                          glfwSetWindowShouldClose(window, GLFW_TRUE);   // second Esc: quit
    }
    if (key == GLFW_KEY_F)  {
        app.flashlightOn = !app.flashlightOn;
        std::printf("flashlight %s\n", app.flashlightOn ? "on" : "off");
    }
    if (key == GLFW_KEY_H)  app.showHelp = !app.showHelp;
    if (key == GLFW_KEY_F3) app.showDebugText = !app.showDebugText;
    if (key == GLFW_KEY_F4) app.showDebugDraw = !app.showDebugDraw;
    if (key == GLFW_KEY_F11) toggleFullscreen(window, app);

    // Title screen: 1 / 2 choose the level, Enter / Space starts Level 1.
    if (st == GameState::Title && !app.showHelp) {
        if (key == GLFW_KEY_1 || key == GLFW_KEY_KP_1) startLevel(window, app, 0);
        if (key == GLFW_KEY_2 || key == GLFW_KEY_KP_2) startLevel(window, app, 1);
        if (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER || key == GLFW_KEY_SPACE) startLevel(window, app, 0);
    }
    // Ending: Enter / Space goes back to the title screen (to choose a level again).
    if ((key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER || key == GLFW_KEY_SPACE) && st == GameState::LevelComplete) {
        app.game.returnToTitle();
        releaseMouse(window, app);
        std::printf("back to the title screen\n");
    }
    if (key == GLFW_KEY_P && app.game.interactive()) {
        app.game.togglePause();
        std::printf(app.game.paused() ? "paused\n" : "resumed\n");
    }
    if (key == GLFW_KEY_R && (app.game.interactive())) {
        app.game.resetLevel();
        std::printf("level reset\n");
    }

    // Explanation window: Enter / Space continues (a right click does too, see the mouse callback).
    if ((key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER || key == GLFW_KEY_SPACE) && st == GameState::Explain && !app.showHelp) {
        if (app.game.dismissExplanation()) audioPlay(Sfx::TerminalOpen);
    }

    // Terminal (Level 2): T opens or closes it; 1 / 2 / 3 answer the question while it is open.
    if (st == GameState::Question && key >= GLFW_KEY_1 && key <= GLFW_KEY_3) {
        int r = app.game.answerQuestion(key - GLFW_KEY_1);
        if (r == 1)      { std::printf("correct: the laser powers on\n");        audioPlay(Sfx::PowerUp); }
        else if (r == 0) { std::printf("wrong answer: try again\n");             audioPlay(Sfx::TerminalWrong); }
    }
    if (key == GLFW_KEY_T) {
        if (st == GameState::Question) app.game.closeTerminal();
        else if (app.mouseCaptured && !app.showHelp && app.game.openTerminal()) {
            std::printf("terminal opened\n");
            audioPlay(Sfx::TerminalOpen);
        }
    }

    // Z / C: slide the targeted mirror one step along its rail (the main loop adds the repeats).
    if (app.mouseCaptured && app.targetMirror >= 0 && !app.showHelp) {
        if (key == GLFW_KEY_Z && slideMirror(app, app.targetMirror, -1)) app.holdZ.press();
        if (key == GLFW_KEY_C && slideMirror(app, app.targetMirror, +1)) app.holdC.press();
    }

    // Q / E: one step on the key press itself (so even a very quick tap counts);
    // the main loop adds repeated steps while the key is held (see HoldRepeat).
    if (app.mouseCaptured && app.targetMirror >= 0 && !app.showHelp) {
        if (key == GLFW_KEY_Q && turnMirror(app, app.targetMirror,  MIRROR_STEP_DEG)) app.holdQ.press();
        if (key == GLFW_KEY_E && turnMirror(app, app.targetMirror, -MIRROR_STEP_DEG)) app.holdE.press();
    }
}

// Left click: choose a level on the title screen, or capture the mouse again after Esc.
static void mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
    AppState& app = *(AppState*)glfwGetWindowUserPointer(window);
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS && app.game.state() == GameState::Explain && !app.showHelp) {
        if (app.game.dismissExplanation()) audioPlay(Sfx::TerminalOpen);     // right click closes the explanation
        return;
    }
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
    if (app.game.state() == GameState::Title) {
        if (app.showHelp) return;
        // The buttons are positioned in framebuffer pixels; the cursor is in window coordinates.
        double mx, my;
        int ww, wh, fw, fh;
        glfwGetCursorPos(window, &mx, &my);
        glfwGetWindowSize(window, &ww, &wh);
        glfwGetFramebufferSize(window, &fw, &fh);
        if (ww <= 0 || wh <= 0) return;
        int index = titleButtonAt(fw, fh, (float)(mx * fw / ww), (float)(my * fh / wh));
        if (index >= 0) startLevel(window, app, index);
    } else if (!app.mouseCaptured) {
        captureMouse(window, app);
    }
}

// Mouse moved: x, y are the cursor position in pixels.
static void cursorPosCallback(GLFWwindow* window, double x, double y) {
    AppState& app = *(AppState*)glfwGetWindowUserPointer(window);
    if (!app.mouseCaptured) return;
    if (app.firstMouse) {                       // first event after capture: just remember it
        app.lastX = x; app.lastY = y;
        app.firstMouse = false;
        return;
    }
    double dx = x - app.lastX, dy = y - app.lastY;
    app.lastX = x; app.lastY = y;               // always track, so there is no jump after a pause
    if (app.game.interactive() && !app.game.paused() && !app.showHelp && app.game.state() != GameState::Question &&
        app.game.state() != GameState::Explain)
        app.camera.look(dx, dy);                // no looking around on the title screen, while paused or reading the help
}

static void errorCallback(int code, const char* description) {
    std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

// Level 2: what to tell the player while the laser is on, depending on which nodes are lit.
static const char* level2Status(const Game& game) {
    bool a = game.sensors().size() > 0 && game.sensors()[0].hit;
    bool b = game.sensors().size() > 1 && game.sensors()[1].hit;
    if (a && b) return "Both nodes are lit. Hold steady!";
    if (a)      return "Node A is lit. Now light Node B too (slide and turn the other mirror).";
    if (b)      return "Node B is lit. Now light Node A too (slide and turn the other mirror).";
    return "Slide (Z / C) and turn (Q / E) the two mirrors until BOTH nodes light up.";
}

// One status line for the bottom of the screen while playing. While the puzzle is unsolved it
// coaches the player according to what the beam is doing, so a first-time player is never stuck.
static const char* statusText(const Game& game) {
    switch (game.state()) {
        case GameState::Playing: {
            if (!game.level().cases.empty()) return level2Status(game);          // Level 2: follow the nodes
            size_t bounces = game.hits().size();                  // how many mirrors are reflecting the beam
            if (bounces == 0)
                return game.level().hint.c_str();
            if (bounces == 1)
                return "One mirror is bouncing the beam. Use the other mirror to guide it to the green sensor.";
            // Two or more mirrors are bouncing the beam: how near does it end to the sensor?
            if (!game.beam().empty()) {
                Vec3 end = game.beam().back().b, sensor = game.level().sensors[0].pos;
                float dx = end.x - sensor.x, dz = end.z - sensor.z;
                if (dx * dx + dz * dz < 2.5f * 2.5f)
                    return "Close! Fine-tune the last mirror (Q / E) until the beam lands on the green sensor.";
            }
            return "Both mirrors are bouncing the beam. Keep turning them (Q / E) until it reaches the green sensor.";
        }
        case GameState::CaseIntro:
            return game.terminalNearby()
                ? "Press T to use the terminal."
                : "The turret has drifted to a new angle. Walk to the glowing terminal in the south-west corner and press T.";
        case GameState::CaseClear:   return "Case cleared! Recalibrating the turret...";
        case GameState::Solved:      return game.level().cases.empty() ? "Sensor hit! Power is coming back..."
                                                                      : "All three cases cleared! Power is coming back...";
        case GameState::DoorOpening: return "The exit door is opening...";
        case GameState::DoorOpen:    return "The exit is open. Walk into the exit!";
        default:                     return "";
    }
}

static const char* stateName(GameState s) {
    switch (s) {
        case GameState::Title:         return "Title";
        case GameState::Playing:       return "Playing";
        case GameState::Solved:        return "Solved";
        case GameState::DoorOpening:   return "DoorOpening";
        case GameState::DoorOpen:      return "DoorOpen";
        case GameState::LevelComplete: return "LevelComplete";
        case GameState::CaseIntro:     return "CaseIntro";
        case GameState::Question:      return "Question";
        case GameState::CaseClear:     return "CaseClear";
        case GameState::Explain:       return "Explain";
    }
    return "?";
}

int main(int argc, char** argv) {
    bool startLevel2 = false;
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "--level2") == 0) startLevel2 = true;

    glfwSetErrorCallback(errorCallback);
    if (!glfwInit()) {
        std::fprintf(stderr, "Could not initialise GLFW\n");
        return 1;
    }

    glfwWindowHint(GLFW_SAMPLES, 4);   // 4x anti-aliasing; default hints otherwise (compatibility context)
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Laser Escape Room", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "Could not create the window / OpenGL context\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);               // vsync

    const char* glRenderer = (const char*)glGetString(GL_RENDERER);
    std::printf("GL_VENDOR   : %s\n", (const char*)glGetString(GL_VENDOR));
    std::printf("GL_RENDERER : %s\n", glRenderer);
    std::printf("GL_VERSION  : %s\n", (const char*)glGetString(GL_VERSION));
    std::fflush(stdout);

    audioInit();                       // sound is optional: if it fails, the game just stays silent

    const float PLAYER_RADIUS = 0.3f;

    AppState app;                      // the game starts on the title screen
    glfwSetWindowUserPointer(window, &app);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);

    // Raw mouse motion = movement straight from the mouse, without Windows' pointer acceleration.
    // GLFW applies it whenever the cursor is disabled (while playing).
    if (glfwRawMouseMotionSupported())
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

    app.holdZ.interval = app.holdC.interval = 1.0f / 8.0f;       // sliding repeats about 8 times per second

    if (startLevel2) {                                           // development switch: skip the title, play Level 2
        startLevel(window, app, 1);
        std::printf("development switch: Level 2 started directly\n");
    }

    glEnable(GL_DEPTH_TEST);
    lightingInit();

    double lastTime = glfwGetTime();
    double titleTimer = 0.0;
    double fpsTimer = 0.0;
    int    fpsFrames = 0;
    float  fps = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        // Delta time: seconds since the previous frame. Clamped to 0.05 s so a lag
        // spike can never throw the player a huge distance in one step.
        double now = glfwGetTime();
        float rawDt = (float)(now - lastTime);
        float dt = rawDt > 0.05f ? 0.05f : rawDt;
        lastTime = now;

        // Frames per second, averaged over half a second.
        fpsTimer += rawDt;
        ++fpsFrames;
        if (fpsTimer >= 0.5) { fps = (float)(fpsFrames / fpsTimer); fpsTimer = 0.0; fpsFrames = 0; }

        Game& game = app.game;
        const Level& level = game.level();

        // The player can act only while a level is being played, not paused, and the mouse is captured.
        const bool active = game.interactive() && !game.paused() && !app.showHelp && app.mouseCaptured
                            && game.state() != GameState::Question && game.state() != GameState::Explain;

        // ---- Walking and collision
        if (active) {
            float fwd = 0, side = 0;
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) fwd  += 1;
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) fwd  -= 1;
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) side += 1;
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) side -= 1;
            app.camera.walk(fwd, side, dt);

            // The player is a circle on the floor (XZ plane). Push it out of walls, pillar,
            // furniture, mirror stands and the door (until it is almost open): you slide along them.
            Vec2 p = toXZ(app.camera.pos);
            resolvePlayer(p, PLAYER_RADIUS, playerBlockers(level, game.mirrors(), game.doorOpenAmount()),
                          level.room.bounds);
            app.camera.pos.x = p.x;
            app.camera.pos.z = p.y;            // Vec2.y holds world Z
        }

        // ---- Aiming: which mirror is under the crosshair? (nearest one within 3 m that is not
        //      hidden behind the pillar, alcove walls or the closed door)
        app.targetMirror = -1;
        if (active) {
            app.targetMirror = findTargetedMirror(app.camera.pos, app.camera.forward(), game.mirrors(),
                                                  laserBlockers(level, game.doorOpenAmount() < 0.5f), 3.0f);
            // Holding Q / E repeats the rotation (the first step already happened in the key callback).
            int repeatsQ = app.holdQ.update(glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS, dt);
            int repeatsE = app.holdE.update(glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS, dt);
            int repeatsZ = app.holdZ.update(glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS, dt);
            int repeatsC = app.holdC.update(glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS, dt);
            for (int i = 0; i < repeatsZ; ++i) slideMirror(app, app.targetMirror, -1);
            for (int i = 0; i < repeatsC; ++i) slideMirror(app, app.targetMirror, +1);
            for (int i = 0; i < repeatsQ; ++i) turnMirror(app, app.targetMirror,  MIRROR_STEP_DEG);
            for (int i = 0; i < repeatsE; ++i) turnMirror(app, app.targetMirror, -MIRROR_STEP_DEG);
        }

        // ---- The game: traces the laser, latches the solve, moves the door, checks the exit
        GameEvents ev = game.update(dt, toXZ(app.camera.pos));
        if (ev.solved)        { std::printf("sensor hit: level solved\n"); audioPlay(Sfx::Success); }
        if (ev.doorOpening)   { std::printf("door opening\n");            audioPlay(Sfx::DoorSlide); }
        if (ev.levelComplete) { std::printf("level complete\n");          audioPlay(Sfx::Success); }
        if (ev.caseCleared)   { std::printf("case %d cleared\n", game.caseIndex() + 1); audioPlay(Sfx::Success); }
        if (ev.caseStarted)   { std::printf("case %d begins: the turret swings, go to the terminal\n", game.caseIndex() + 1); }
        if (ev.levelLoaded)   { std::printf("next level loaded\n"); }

        // The laser hum plays while a level is being played (not on the title or ending screen, not paused).
        audioSetLaserHum(game.interactive() && !game.paused());

        // A level was (re)loaded: put the player at its spawn point.
        if (game.takeSpawnRequest()) {
            app.camera.pos   = game.level().spawnPos;
            app.camera.yaw   = radians(game.level().spawnYawDeg);
            app.camera.pitch = 0.0f;
            app.targetMirror = -1;
        }

        // Show position and angles in the title bar 4 times per second.
        titleTimer += dt;
        if (titleTimer > 0.25) {
            titleTimer = 0.0;
            char title[160];
            std::snprintf(title, sizeof(title),
                "Laser Escape Room | pos (%.1f, %.1f, %.1f) | yaw %.0f  pitch %.0f%s",
                app.camera.pos.x, app.camera.pos.y, app.camera.pos.z,
                degrees(app.camera.yaw), degrees(app.camera.pitch),
                (game.interactive() && !app.mouseCaptured) ? " | mouse free: click to capture, Esc to quit" : "");
            glfwSetWindowTitle(window, title);
        }

        // Viewport and aspect ratio from the real framebuffer size, every frame -> resizing works.
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        if (w == 0 || h == 0) {                    // window minimised: nothing to draw, wait for events
            glfwWaitEventsTimeout(0.1);
            continue;
        }
        glViewport(0, 0, w, h);

        glClearColor(0.01f, 0.01f, 0.02f, 1.0f);   // almost black: it is a dark room
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        applyPerspective(60.0f, (float)w / (float)h, 0.1f, 50.0f);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        Vec3 eye = app.camera.pos;
        applyLookAt(eye, eye + app.camera.forward(), { 0.0f, 1.0f, 0.0f });

        // Lights: set right after the view matrix (see lighting.h for why).
        //  The flashlight power stutters for ~1.4 s after a level starts (emergency power flicker).
        lightingUpdate(eye, app.camera.forward(), app.flashlightOn, game.roomLight(), game.flashlightPower());

        // ---- 1) Opaque, lit geometry (time = world time, so a pause freezes the fan and beacon)
        const float time = game.worldTime();
        drawRoomShell(level.room);
        drawObstacles(level);
        drawDoor(level.door, game.doorOpenAmount());
        for (int i = 0; i < (int)game.mirrors().size(); ++i)
            drawMirror(game.mirrors()[i], i == app.targetMirror);   // targeted mirror gets a highlight frame
        if (level.turret) drawTurret(game.emitter(), game.turretAimDeg(), game.laserOn(), time);   // Level 2: freestanding, swings
        else              drawEmitter(level.emitter, time);                        // Level 1: fixed on the wall
        for (size_t i = 0; i < level.sensors.size(); ++i)                          // lit while the beam touches it, and for good once solved
            drawSensor(level.sensors[i], game.solved() || game.sensors()[i].hit, time);
        const int ledMode = game.solved() ? 2 : (game.state() == GameState::CaseClear ? 1 : 0);   // rack LEDs: blink / flash green / steady green
        drawLabProps(level, game.solved(), time, ledMode);
        drawTerminals(level, game.laserOn(), game.terminalNearby(), time);          // Level 2 terminal: amber waiting, green powered
        drawRails(game.mirrors());                                                 // rails of sliding mirrors
        for (const Mirror& m : game.mirrors())                                     // translucent panes LAST (blending, no depth writes)
            if (m.kind == MirrorKind::Splitter) drawSplitterGlass(m);

        // ---- 2) The beam (blended, must come after everything opaque)
        drawLaser(game.emitter(), game.beam(), game.hits(), game.sensors(), eye, time);

        // ---- 3) Debug drawing, then the 2D overlay, always last
        if (app.showDebugDraw)
            drawDebug(level, game.mirrors(), game.beam(), game.hits(), game.doorOpenAmount());

        // Which level button is the mouse over? (title screen only)
        app.titleHover = -1;
        if (game.state() == GameState::Title && !app.showHelp) {
            double mx, my; int ww, wh;
            glfwGetCursorPos(window, &mx, &my);
            glfwGetWindowSize(window, &ww, &wh);
            if (ww > 0 && wh > 0) app.titleHover = titleButtonAt(w, h, (float)(mx * w / ww), (float)(my * h / wh));
        }

        hudBegin(w, h);
        const float cx = w * 0.5f;
        const float s  = uiScale(w, h);                              // text scale that fits this window

        if (app.showHelp) {
            drawHelpOverlay(w, h, !game.level().cases.empty());      // H: controls and how the beam behaves
        } else if (game.state() == GameState::Title) {
            drawTitleScreen(w, h, app.titleHover);
        } else {
            if (game.interactive() && app.mouseCaptured && !game.paused() && game.state() != GameState::Question &&
                game.state() != GameState::Explain) {
                hudCrosshair(w, h, app.targetMirror >= 0);
                if (app.targetMirror >= 0) {
                    char hint[120];
                    const Mirror& tm = game.mirrors()[app.targetMirror];
                    if (tm.kind == MirrorKind::Splitter)
                        std::snprintf(hint, sizeof(hint), "Beam splitter (fixed): it splits the beam in two");
                    else if (tm.hasRail())
                        std::snprintf(hint, sizeof(hint), "Q / E: turn (%.0f deg)    Z / C: slide (%d / %d)", tm.yawDeg, tm.slideStep, tm.slideSteps);
                    else
                        std::snprintf(hint, sizeof(hint), "Q / E: turn mirror  (%.0f deg)", tm.yawDeg);
                    hudTextCentered(cx, h * 0.5f + 28.0f, hint, s, 0.8f, 1.0f, 0.8f);

                    // Physics readout: is the laser reflecting off the front of THIS mirror right now?
                    const MirrorHit* hit = nullptr;
                    for (const MirrorHit& mh : game.hits())
                        if (mh.mirror == app.targetMirror) { hit = &mh; break; }
                    drawPhysicsReadout(w, h, hit != nullptr, hit ? hit->incidenceDeg : 0.0f,
                                       hit ? hit->reflectionDeg : 0.0f);
                }
            }
            if (game.interactive()) {
                // Coaching / status line at the bottom, level name and help reminder at the top left.
                hudParagraph(cx, h - 24.0f - 40.0f * s, w * 0.8f, statusText(game), s, 1.0f, 1.0f, 0.75f, true);
                if (!app.showDebugText) {
                    if (!game.level().cases.empty()) {                        // Level 2: case number, node states, hold bar
                        bool a = game.sensors().size() > 0 && game.sensors()[0].hit;
                        bool b = game.sensors().size() > 1 && game.sensors()[1].hit;
                        drawLevel2Status(w, h, game.caseIndex() + 1, game.caseTotal(), a, b,
                                         game.state() == GameState::Playing ? game.holdProgress() : 0.0f);
                    } else {
                        char top[140];
                        std::snprintf(top, sizeof(top), "Level %d: %s     H = help", game.levelIndex() + 1, game.level().name.c_str());
                        hudText(10.0f, 10.0f, top, 0.9f * s, 0.8f, 0.8f, 0.8f);
                    }
                }
            }
            if (game.state() == GameState::Question)
                drawQuestionOverlay(w, h, game.question(), game.wrongAnswerShown());
            if (game.state() == GameState::Playing && !game.realWorldFact().empty() && !game.paused())
                drawFactBanner(w, h, game.realWorldFact().c_str());
            if (game.state() == GameState::Explain)
                drawExplanationOverlay(w, h, game.explanation());
            if (game.paused())                              drawPauseScreen(w, h);
            if (game.state() == GameState::LevelComplete)   drawEndingScreen(w, h);
        }

        if (app.showDebugText) {
            char line[200];
            float y = 8.0f;
            const float step = 18.0f;
            std::snprintf(line, sizeof(line), "FPS %.0f", fps);
            hudText(8, y, line, 2.0f, 1.0f, 1.0f, 0.4f); y += step;
            std::snprintf(line, sizeof(line), "GPU %s", glRenderer ? glRenderer : "?");
            hudText(8, y, line, 2.0f, 0.9f, 0.9f, 0.9f); y += step;
            std::snprintf(line, sizeof(line), "state %s%s   level %d   case %d/%d   laser %s   door %.2f   room light %.2f",
                          stateName(game.state()), game.paused() ? " (paused)" : "",
                          game.levelIndex() + 1, game.caseIndex() + 1, game.caseTotal(), game.laserOn() ? "on" : "off",
                          game.doorOpenAmount(), game.roomLight());
            hudText(8, y, line, 2.0f, 0.9f, 0.9f, 0.9f); y += step;
            std::snprintf(line, sizeof(line), "pos %.2f %.2f %.2f   yaw %.0f  pitch %.0f",
                          app.camera.pos.x, app.camera.pos.y, app.camera.pos.z,
                          degrees(app.camera.yaw), degrees(app.camera.pitch));
            hudText(8, y, line, 2.0f, 0.9f, 0.9f, 0.9f); y += step;
            std::snprintf(line, sizeof(line), "laser: %d segments, %d mirror hits, sensor hit: %s, solved: %s",
                          (int)game.beam().size(), (int)game.hits().size(),
                          game.sensorHitNow() ? "YES" : "no", game.solved() ? "YES" : "no");
            hudText(8, y, line, 2.0f, 1.0f, 0.5f, 0.5f); y += step;
            for (size_t i = 0; i < game.mirrors().size(); ++i) {
                if (i < level.solutionYawDeg.size())
                    std::snprintf(line, sizeof(line), "mirror %d yaw %.0f  (solution %.0f)", (int)i,
                                  game.mirrors()[i].yawDeg, level.solutionYawDeg[i]);
                else
                    std::snprintf(line, sizeof(line), "mirror %d yaw %.0f  slide %d / %d", (int)i,
                                  game.mirrors()[i].yawDeg, game.mirrors()[i].slideStep, game.mirrors()[i].slideSteps);
                hudText(8, y, line, 2.0f, 0.7f, 0.9f, 1.0f); y += step;
            }
            for (size_t i = 0; i < game.hits().size(); ++i) {
                std::snprintf(line, sizeof(line), "hit %d: incidence %.0f  reflection %.0f",
                              (int)i, game.hits()[i].incidenceDeg, game.hits()[i].reflectionDeg);
                hudText(8, y, line, 2.0f, 0.7f, 0.9f, 1.0f); y += step;
            }
            std::snprintf(line, sizeof(line), "targeted mirror: %d   (Q/E turn, R reset, P pause, F4 debug draw)", app.targetMirror);
            hudText(8, y, line, 2.0f, 0.6f, 0.6f, 0.6f);
        }
        hudEnd();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    audioShutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
