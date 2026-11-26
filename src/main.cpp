// main.cpp - Step 1 smoke test.
// Opens a window with GLFW, prints which GPU/OpenGL we got, and draws a
// spinning coloured triangle using the fixed-function pipeline
// (glRotatef + glBegin/glEnd), exactly like the lab programs.
// Esc quits.

#ifdef _WIN32
#include <windows.h>   // must come before GL/gl.h on Windows
// Laptops with two GPUs (Intel + NVIDIA/AMD): exporting these two symbols
// asks the driver to run this program on the faster, dedicated GPU.
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

#include <GLFW/glfw3.h>   // also includes the system OpenGL header (GL/gl.h)
#include <cstdio>

// Called by GLFW when a key is pressed or released.
static void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

// GLFW reports its errors through this callback.
static void errorCallback(int code, const char* description) {
    std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

int main() {
    glfwSetErrorCallback(errorCallback);
    if (!glfwInit()) {
        std::fprintf(stderr, "Could not initialise GLFW\n");
        return 1;
    }

    // Default hints only (no core profile) -> we get a compatibility context
    // where the old fixed-function calls (glBegin, glRotatef, ...) work.
    glfwWindowHint(GLFW_SAMPLES, 4);   // 4x anti-aliasing (on by default once requested)
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Laser Escape Room - smoke test", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "Could not create the window / OpenGL context\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);               // vsync: wait for the monitor refresh
    glfwSetKeyCallback(window, keyCallback);

    // Tell the student which GPU and OpenGL version we are actually running on.
    std::printf("GL_VENDOR   : %s\n", (const char*)glGetString(GL_VENDOR));
    std::printf("GL_RENDERER : %s\n", (const char*)glGetString(GL_RENDERER));
    std::printf("GL_VERSION  : %s\n", (const char*)glGetString(GL_VERSION));
    std::fflush(stdout);

    while (!glfwWindowShouldClose(window)) {
        // Keep the viewport and aspect ratio correct when the window is resized.
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        if (h == 0) h = 1;                       // minimised window
        glViewport(0, 0, w, h);
        float aspect = (float)w / (float)h;

        glClearColor(0.05f, 0.06f, 0.09f, 1.0f); // dark blue-grey background
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Simple 2D projection that does not stretch the triangle.
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(-aspect, aspect, -1.0, 1.0, -1.0, 1.0);

        // Model transform: rotate about the Z axis, 60 degrees per second.
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        float angle = (float)glfwGetTime() * 60.0f;
        glRotatef(angle, 0.0f, 0.0f, 1.0f);

        // One triangle, a different colour at each corner (OpenGL blends them).
        glBegin(GL_TRIANGLES);
            glColor3f(1.0f, 0.2f, 0.2f); glVertex2f( 0.0f,   0.6f);
            glColor3f(0.2f, 1.0f, 0.2f); glVertex2f(-0.52f, -0.3f);
            glColor3f(0.2f, 0.4f, 1.0f); glVertex2f( 0.52f, -0.3f);
        glEnd();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
