// main.cpp - Step 9: aim at a mirror and turn it.
// Level 1 room, flashlight, props and the live laser. Aim the crosshair at a
// mirror (it gets a yellow frame and the crosshair turns green) and turn it
// with Q / E: the beam follows immediately.
//
// Keys:  WASD move, mouse look, Q / E turn the targeted mirror by 5 degrees
//        (Q counter-clockwise, E clockwise, seen from above; hold to repeat),
//        F flashlight, R reset mirrors,
//        F3 debug text, F4 debug drawing (normals, hit points, collision boxes),
//        Esc free the mouse / quit (click captures the mouse again).
// TEMPORARY test key (Step 11 replaces it): L fades the room light on/off.

#include "gfx/gl.h"
#include "gfx/view.h"
#include "gfx/draw.h"
#include "gfx/props.h"
#include "gfx/lighting.h"
#include "gfx/laser_render.h"
#include "gfx/debug_draw.h"
#include "ui/hud.h"
#include "game/camera.h"
#include "game/interaction.h"
#include "core/levels.h"
#include "core/laser.h"
#include "core/collision.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <cmath>
#include <vector>

// Everything the GLFW callbacks need to share with the main loop.
struct AppState {
    Camera camera;
    bool   mouseCaptured = false;
    bool   firstMouse    = true;     // ignore the first mouse event after capturing (avoids a jump)
    double lastX = 0, lastY = 0;

    bool  flashlightOn  = true;      // F toggles
    bool  roomLightWant = false;     // L toggles (temporary test key, Step 11 replaces it)
    float roomLightFade = 0.0f;      // 0..1 progress of the fade, moves towards the wanted state

    bool  showDebugText = false;     // F3
    bool  showDebugDraw = false;     // F4

    const Level*        level = nullptr;
    std::vector<Mirror> mirrors;     // working copy of the level's mirrors (their yaw changes in play)

    int        targetMirror = -1;    // mirror under the crosshair this frame, or -1
    HoldRepeat holdQ, holdE;         // hold-to-repeat state for the rotate keys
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

// Turns a mirror by deltaDeg and prints the new angle.
static void turnMirror(AppState& app, int index, float deltaDeg) {
    if (index < 0 || index >= (int)app.mirrors.size()) return;
    Mirror& m = app.mirrors[index];
    m.yawDeg = wrapYawDeg(m.yawDeg + deltaDeg);
    std::printf("mirror %d rotated to %.0f deg\n", index, m.yawDeg);
}

// Key pressed/released/repeated (one-shot keys only; WASD is polled every frame instead).
static void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    AppState& app = *(AppState*)glfwGetWindowUserPointer(window);
    const bool pressed = (action == GLFW_PRESS);

    if (key == GLFW_KEY_ESCAPE && pressed) {
        if (app.mouseCaptured) releaseMouse(window, app);          // first Esc: free the mouse
        else glfwSetWindowShouldClose(window, GLFW_TRUE);          // second Esc: quit
    }
    if (key == GLFW_KEY_F && pressed) {
        app.flashlightOn = !app.flashlightOn;
        std::printf("flashlight %s\n", app.flashlightOn ? "on" : "off");
    }
    if (key == GLFW_KEY_L && pressed) {                            // temporary test key
        app.roomLightWant = !app.roomLightWant;
        std::printf("room light fading %s\n", app.roomLightWant ? "on" : "off");
    }
    if (key == GLFW_KEY_F3 && pressed) app.showDebugText = !app.showDebugText;
    if (key == GLFW_KEY_F4 && pressed) app.showDebugDraw = !app.showDebugDraw;
    if (key == GLFW_KEY_R && pressed) {                            // reset the mirrors to their start angles
        app.mirrors = app.level->mirrors;
        std::printf("mirrors reset\n");
    }

    // Q / E: one step on the key press itself (so even a very quick tap counts);
    // the main loop adds repeated steps while the key is held (see HoldRepeat).
    if (pressed && app.mouseCaptured && app.targetMirror >= 0) {
        if (key == GLFW_KEY_Q) { turnMirror(app, app.targetMirror,  MIRROR_STEP_DEG); app.holdQ.press(); }
        if (key == GLFW_KEY_E) { turnMirror(app, app.targetMirror, -MIRROR_STEP_DEG); app.holdE.press(); }
    }
}

// Left click while the mouse is free -> capture it again.
static void mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
    AppState& app = *(AppState*)glfwGetWindowUserPointer(window);
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && !app.mouseCaptured)
        captureMouse(window, app);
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
    app.camera.look(x - app.lastX, y - app.lastY);   // movement since the last event
    app.lastX = x; app.lastY = y;
}

static void errorCallback(int code, const char* description) {
    std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

int main() {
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

    // Level 1. The mirrors are copied so we can rotate them without touching the level data.
    const Level& level = allLevels()[0];
    float doorOpenAmount = 0.0f;               // 0 = closed (the door logic arrives in Step 11)
    const float PLAYER_RADIUS = 0.3f;

    AppState app;
    app.level   = &level;
    app.mirrors = level.mirrors;
    app.camera.pos = level.spawnPos;
    app.camera.yaw = radians(level.spawnYawDeg);
    glfwSetWindowUserPointer(window, &app);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);

    // Raw mouse motion = movement straight from the mouse, without Windows' pointer acceleration.
    // It only works while the cursor is disabled, so set it before capturing.
    if (glfwRawMouseMotionSupported())
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    captureMouse(window, app);

    glEnable(GL_DEPTH_TEST);
    lightingInit();

    double lastTime = glfwGetTime();
    double titleTimer = 0.0;
    double fpsTimer = 0.0;
    int    fpsFrames = 0;
    float  fps = 0.0f;
    bool   sensorWasHit = false;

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

        // WASD is polled every frame (smooth movement); only while the mouse is captured.
        if (app.mouseCaptured) {
            float fwd = 0, side = 0;
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) fwd  += 1;
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) fwd  -= 1;
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) side += 1;
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) side -= 1;
            app.camera.walk(fwd, side, dt);

            // Collision: the player is a circle on the floor (XZ plane). Push it out of
            // walls, pillar, door and mirror stands; this makes you slide along them.
            Vec2 p = toXZ(app.camera.pos);
            resolvePlayer(p, PLAYER_RADIUS, playerBlockers(level, app.mirrors, doorOpenAmount), level.room.bounds);
            app.camera.pos.x = p.x;
            app.camera.pos.z = p.y;            // Vec2.y holds world Z
        }

        // Room light fade: moves towards its wanted state, taking 2 seconds end to end.
        float fadeStep = dt / 2.0f;
        if (app.roomLightWant) app.roomLightFade = clampf(app.roomLightFade + fadeStep, 0.0f, 1.0f);
        else                   app.roomLightFade = clampf(app.roomLightFade - fadeStep, 0.0f, 1.0f);

        // ---- Aiming: which mirror is under the crosshair? (nearest one within 3 m that is not
        //      hidden behind the pillar, alcove walls or the closed door)
        app.targetMirror = -1;
        if (app.mouseCaptured) {
            app.targetMirror = findTargetedMirror(app.camera.pos, app.camera.forward(), app.mirrors,
                                                  laserBlockers(level, doorOpenAmount < 0.5f), 3.0f);
            // Holding Q / E repeats the rotation (the first step already happened in the key callback).
            int repeatsQ = app.holdQ.update(glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS, dt);
            int repeatsE = app.holdE.update(glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS, dt);
            for (int i = 0; i < repeatsQ; ++i) turnMirror(app, app.targetMirror,  MIRROR_STEP_DEG);
            for (int i = 0; i < repeatsE; ++i) turnMirror(app, app.targetMirror, -MIRROR_STEP_DEG);
        }

        // ---- The laser: traced EVERY frame from the current mirror angles, so what you see
        //      is always what the maths says. The closed door blocks the beam too.
        Sensor sensor = level.sensor;                     // traceLaser resets and sets sensor.hit
        std::vector<MirrorHit> hits;
        std::vector<LaserSegment> segments = traceLaser(
            level.emitter, app.mirrors, laserBlockers(level, doorOpenAmount < 0.5f),
            level.room, sensor, 8, &hits);
        if (sensor.hit != sensorWasHit) {
            std::printf(sensor.hit ? "sensor hit\n" : "sensor lost\n");
            sensorWasHit = sensor.hit;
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
                app.mouseCaptured ? (app.flashlightOn ? "" : " | flashlight off")
                                  : " | mouse free: click to capture, Esc to quit");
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
        lightingUpdate(eye, app.camera.forward(), app.flashlightOn, roomLightLevel(app.roomLightFade));

        // ---- 1) Opaque, lit geometry
        float time = (float)now;
        bool  solved = false;                      // Step 11 sets this when the sensor is hit
        drawRoomShell(level.room);
        drawObstacles(level);
        drawDoor(level.door, doorOpenAmount);
        for (int i = 0; i < (int)app.mirrors.size(); ++i)
            drawMirror(app.mirrors[i], i == app.targetMirror);      // targeted mirror gets a highlight frame
        drawEmitter(level.emitter, time);
        drawSensor(level.sensor, sensor.hit, time);
        drawLabProps(level, solved, time);

        // ---- 2) The beam (blended, must come after everything opaque)
        drawLaser(level.emitter, segments, hits, sensor.hit, level.sensor.pos, eye, time);

        // ---- 3) Debug drawing and 2D text, always last
        if (app.showDebugDraw)
            drawDebug(level, app.mirrors, segments, hits, doorOpenAmount);

        // 2D overlay: crosshair (green over a mirror) and a hint while a mirror is targeted.
        hudBegin(w, h);
        if (app.mouseCaptured) {
            hudCrosshair(w, h, app.targetMirror >= 0);
            if (app.targetMirror >= 0) {
                char hint[80];
                std::snprintf(hint, sizeof(hint), "Q / E: turn mirror  (%.0f deg)", app.mirrors[app.targetMirror].yawDeg);
                hudTextCentered(w * 0.5f, h * 0.5f + 28.0f, hint, 2.0f, 0.8f, 1.0f, 0.8f);
            }
        }

        if (app.showDebugText) {
            char line[200];
            float y = 8.0f;
            const float step = 18.0f;
            std::snprintf(line, sizeof(line), "FPS %.0f", fps);
            hudText(8, y, line, 2.0f, 1.0f, 1.0f, 0.4f); y += step;
            std::snprintf(line, sizeof(line), "GPU %s", glRenderer ? glRenderer : "?");
            hudText(8, y, line, 2.0f, 0.9f, 0.9f, 0.9f); y += step;
            std::snprintf(line, sizeof(line), "pos %.2f %.2f %.2f   yaw %.0f  pitch %.0f",
                          app.camera.pos.x, app.camera.pos.y, app.camera.pos.z,
                          degrees(app.camera.yaw), degrees(app.camera.pitch));
            hudText(8, y, line, 2.0f, 0.9f, 0.9f, 0.9f); y += step;
            std::snprintf(line, sizeof(line), "laser: %d segments, %d mirror hits, sensor hit: %s",
                          (int)segments.size(), (int)hits.size(), sensor.hit ? "YES" : "no");
            hudText(8, y, line, 2.0f, 1.0f, 0.5f, 0.5f); y += step;
            for (size_t i = 0; i < app.mirrors.size(); ++i) {
                std::snprintf(line, sizeof(line), "mirror %d yaw %.0f  (solution %.0f)", (int)i,
                              app.mirrors[i].yawDeg, level.solutionYawDeg[i]);
                hudText(8, y, line, 2.0f, 0.7f, 0.9f, 1.0f); y += step;
            }
            for (size_t i = 0; i < hits.size(); ++i) {
                std::snprintf(line, sizeof(line), "hit %d: incidence %.0f  reflection %.0f",
                              (int)i, hits[i].incidenceDeg, hits[i].reflectionDeg);
                hudText(8, y, line, 2.0f, 0.7f, 0.9f, 1.0f); y += step;
            }
            std::snprintf(line, sizeof(line), "targeted mirror: %d   (Q/E turn, R reset, F4 debug draw)", app.targetMirror);
            hudText(8, y, line, 2.0f, 0.6f, 0.6f, 0.6f);
        }
        hudEnd();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
