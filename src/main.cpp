// main.cpp - Step 6: Level 1 room with collision and lighting.
// The room is nearly dark; your flashlight (F toggles it) follows where you look.
// Walk with WASD, look with the mouse. You cannot leave the room or walk through
// the pillar, alcove walls, closed door or mirror stands.
// Esc releases the mouse; click captures it again; Esc again quits.
// TEMPORARY test key: L fades the room light on/off (the real trigger, solving
// the puzzle, arrives in Step 11). The window title shows position and angles.

#include "gfx/gl.h"
#include "gfx/view.h"
#include "gfx/draw.h"
#include "gfx/props.h"
#include "gfx/lighting.h"
#include "game/camera.h"
#include "core/levels.h"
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
};

static void captureMouse(GLFWwindow* window, AppState& app) {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);   // hide and lock the cursor
    app.mouseCaptured = true;
    app.firstMouse = true;
}

static void releaseMouse(GLFWwindow* window, AppState& app) {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    app.mouseCaptured = false;
}

// Key pressed/released (one-shot keys only; WASD is polled every frame instead).
static void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    AppState& app = *(AppState*)glfwGetWindowUserPointer(window);
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        if (app.mouseCaptured) releaseMouse(window, app);          // first Esc: free the mouse
        else glfwSetWindowShouldClose(window, GLFW_TRUE);          // second Esc: quit
    }
    if (key == GLFW_KEY_F && action == GLFW_PRESS) {
        app.flashlightOn = !app.flashlightOn;
        std::printf("flashlight %s\n", app.flashlightOn ? "on" : "off");
    }
    if (key == GLFW_KEY_L && action == GLFW_PRESS) {               // temporary test key
        app.roomLightWant = !app.roomLightWant;
        std::printf("room light fading %s\n", app.roomLightWant ? "on" : "off");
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

    std::printf("GL_VENDOR   : %s\n", (const char*)glGetString(GL_VENDOR));
    std::printf("GL_RENDERER : %s\n", (const char*)glGetString(GL_RENDERER));
    std::printf("GL_VERSION  : %s\n", (const char*)glGetString(GL_VERSION));
    std::fflush(stdout);

    // Level 1: the mirrors are copied so we can rotate them later without touching the level data.
    const Level& level = allLevels()[0];
    std::vector<Mirror> mirrors = level.mirrors;
    float doorOpenAmount = 0.0f;               // 0 = closed (the door logic arrives in Step 11)
    const float PLAYER_RADIUS = 0.3f;

    AppState app;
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

    while (!glfwWindowShouldClose(window)) {
        // Delta time: seconds since the previous frame. Clamped to 0.05 s so a lag
        // spike can never throw the player a huge distance in one step.
        double now = glfwGetTime();
        float dt = (float)(now - lastTime);
        lastTime = now;
        if (dt > 0.05f) dt = 0.05f;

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
            resolvePlayer(p, PLAYER_RADIUS, playerBlockers(level, mirrors, doorOpenAmount), level.room.bounds);
            app.camera.pos.x = p.x;
            app.camera.pos.z = p.y;            // Vec2.y holds world Z
        }

        // Room light fade: moves towards its wanted state, taking 2 seconds end to end.
        float fadeStep = dt / 2.0f;
        if (app.roomLightWant) app.roomLightFade = clampf(app.roomLightFade + fadeStep, 0.0f, 1.0f);
        else                   app.roomLightFade = clampf(app.roomLightFade - fadeStep, 0.0f, 1.0f);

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
        if (h == 0) h = 1;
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

        drawRoomShell(level.room);
        drawObstacles(level);
        drawDoor(level.door, doorOpenAmount);
        float time = (float)now;
        bool  solved = false;                      // Step 11 sets this when the sensor is hit
        for (const Mirror& m : mirrors) drawMirror(m, false);
        drawEmitter(level.emitter, time);
        drawSensor(level.sensor, false, time);     // lit = false until the laser is drawn and traced (Step 8)
        drawLabProps(level, solved, time);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
