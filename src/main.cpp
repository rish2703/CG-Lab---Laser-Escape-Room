// main.cpp - Step 3 test scene.
// A camera slowly circles a lit red cube (spinning) and a blue cylinder on a
// grey floor. This checks: our own perspective + lookAt matrices, the depth
// buffer (near objects hide far ones), normals/lighting on every shape, and
// window resizing. Esc quits.
// (The real game loop replaces this from Step 4 onwards.)

#include "gfx/gl.h"
#include "gfx/view.h"
#include "gfx/draw.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <cmath>

// Called by GLFW when a key is pressed or released.
static void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

// GLFW reports its errors through this callback.
static void errorCallback(int code, const char* description) {
    std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

// Temporary lighting for the test scene (the real lights come in Step 6):
// one white directional light from above-front plus a little ambient.
static void setupTestLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE);                                  // keep normals unit length after scaling
    glEnable(GL_COLOR_MATERIAL);                             // glColor sets the material colour
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    GLfloat ambient[4] = { 0.2f, 0.2f, 0.25f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
    GLfloat white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_DIFFUSE, white);
}

int main() {
    glfwSetErrorCallback(errorCallback);
    if (!glfwInit()) {
        std::fprintf(stderr, "Could not initialise GLFW\n");
        return 1;
    }

    // Default hints only (no core profile) -> compatibility context where the
    // fixed-function calls (glBegin, glRotatef, glLight*) work.
    glfwWindowHint(GLFW_SAMPLES, 4);   // 4x anti-aliasing
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Laser Escape Room - Step 3 test scene", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "Could not create the window / OpenGL context\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);               // vsync
    glfwSetKeyCallback(window, keyCallback);

    std::printf("GL_VENDOR   : %s\n", (const char*)glGetString(GL_VENDOR));
    std::printf("GL_RENDERER : %s\n", (const char*)glGetString(GL_RENDERER));
    std::printf("GL_VERSION  : %s\n", (const char*)glGetString(GL_VERSION));
    std::fflush(stdout);

    glEnable(GL_DEPTH_TEST);           // visible-surface detection with the depth buffer
    setupTestLighting();

    while (!glfwWindowShouldClose(window)) {
        float time = (float)glfwGetTime();

        // Recompute the viewport and aspect ratio every frame -> resizing works.
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        if (h == 0) h = 1;             // minimised window
        glViewport(0, 0, w, h);

        glClearColor(0.05f, 0.06f, 0.09f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Projection: 60 degree vertical field of view, near 0.1 m, far 50 m.
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        applyPerspective(60.0f, (float)w / (float)h, 0.1f, 50.0f);

        // View: the camera circles the origin once every ~30 s, 2.5 m up.
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        float orbit = time * 0.2f;
        Vec3 eye = { 5.0f * std::sin(orbit), 2.5f, 5.0f * std::cos(orbit) };
        applyLookAt(eye, { 0.0f, 0.5f, 0.0f }, { 0.0f, 1.0f, 0.0f });

        // Light direction is set AFTER the view matrix, so it is fixed in the
        // world (w = 0 means directional: light coming from this direction).
        GLfloat lightDir[4] = { 0.4f, 1.0f, 0.6f, 0.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, lightDir);

        // Floor: 6 x 6 m grid, normal +Y.
        glColor3f(0.45f, 0.45f, 0.5f);
        drawGridQuad({ -3, 0, -3 }, { 0, 0, 6 }, { 6, 0, 0 }, 12, 12, { 0, 1, 0 });

        // Red cube spinning about its own vertical axis: translate, then rotate.
        glPushMatrix();
        glTranslatef(-0.8f, 0.5f, 0.0f);
        glRotatef(time * 45.0f, 0, 1, 0);
        glColor3f(0.85f, 0.2f, 0.2f);
        drawBoxCentered({ 1.0f, 1.0f, 1.0f });
        glPopMatrix();

        // Blue cylinder behind/next to it (depth ordering changes as we orbit).
        glPushMatrix();
        glTranslatef(0.8f, 0.0f, -0.4f);
        glColor3f(0.2f, 0.4f, 0.9f);
        drawCylinder(0.45f, 1.6f, 32);
        glPopMatrix();

        // Small yellow disc lying on the floor in front.
        glPushMatrix();
        glTranslatef(0.3f, 0.01f, 1.4f);                    // 1 cm up: avoids fighting with the floor
        glColor3f(0.9f, 0.8f, 0.2f);
        drawDisc(0.35f, 32);
        glPopMatrix();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
