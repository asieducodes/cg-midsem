// Part A - rasterization with OpenGL 3.3 Core.
//
// Controls:  W/A/S/D move | Q/E down/up | mouse look | scroll = zoom (FOV)
//            R reset camera | P save screenshot | Esc quit
// Flag:      --shot   render the start pose, save output/opengl_screenshot.png, exit
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "scene.h"
#include "camera.h"
#include "shader.h"
#include "sphere_mesh.h"

#ifndef SHADER_DIR
#define SHADER_DIR "shaders"
#endif
#ifndef OUTPUT_DIR
#define OUTPUT_DIR "."
#endif

// ---- global input state (GLFW callbacks cannot take extra arguments) ----
static FpsCamera g_camera;
static bool   g_firstMouse = true;
static double g_lastX = 0.0, g_lastY = 0.0;
static bool   g_screenshotRequested = false;

static void framebufferSizeCallback(GLFWwindow*, int w, int h) { glViewport(0, 0, w, h); }

static void mouseCallback(GLFWwindow*, double x, double y) {
    if (g_firstMouse) { g_lastX = x; g_lastY = y; g_firstMouse = false; }
    const float dx = static_cast<float>(x - g_lastX);
    const float dy = static_cast<float>(g_lastY - y);   // screen y grows downward
    g_lastX = x; g_lastY = y;
    g_camera.rotate(dx, dy);
}

static void scrollCallback(GLFWwindow*, double, double yoff) {
    g_camera.fovDeg = glm::clamp(g_camera.fovDeg - static_cast<float>(yoff) * 2.0f, 20.0f, 100.0f);
}

static void keyCallback(GLFWwindow* win, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(win, GLFW_TRUE);
    if (key == GLFW_KEY_R)      g_camera.reset();
    if (key == GLFW_KEY_P)      g_screenshotRequested = true;
}

static void processMovement(GLFWwindow* win, float dt) {
    using M = FpsCamera::Move;
    if (glfwGetKey(win, GLFW_KEY_W) == GLFW_PRESS) g_camera.move(M::Forward,  dt);
    if (glfwGetKey(win, GLFW_KEY_S) == GLFW_PRESS) g_camera.move(M::Backward, dt);
    if (glfwGetKey(win, GLFW_KEY_A) == GLFW_PRESS) g_camera.move(M::Left,     dt);
    if (glfwGetKey(win, GLFW_KEY_D) == GLFW_PRESS) g_camera.move(M::Right,    dt);
    if (glfwGetKey(win, GLFW_KEY_E) == GLFW_PRESS) g_camera.move(M::Up,       dt);
    if (glfwGetKey(win, GLFW_KEY_Q) == GLFW_PRESS) g_camera.move(M::Down,     dt);
}

// Read the back buffer and save it as PNG (call after drawing, before swapping)
static void saveScreenshot(int w, int h, const std::string& path) {
    std::vector<unsigned char> pixels(static_cast<size_t>(w) * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    stbi_flip_vertically_on_write(1);   // OpenGL origin is bottom-left, PNG is top-left
    if (stbi_write_png(path.c_str(), w, h, 3, pixels.data(), w * 3))
        std::cout << "Saved screenshot: " << path << '\n';
    else
        std::cerr << "Failed to save screenshot: " << path << '\n';
}

int main(int argc, char** argv) {
    const bool shotMode = (argc > 1 && std::strcmp(argv[1], "--shot") == 0);

    if (!glfwInit()) { std::cerr << "Failed to init GLFW\n"; return 1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);   // fixed size keeps the 16:9 aspect of the ray tracer

    GLFWwindow* window = glfwCreateWindow(scene::IMAGE_WIDTH, scene::IMAGE_HEIGHT,
                                          "Part A - OpenGL Rasterizer", nullptr, nullptr);
    if (!window) { std::cerr << "Failed to create window\n"; glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "Failed to load OpenGL functions\n"; return 1;
    }
    std::cout << "OpenGL " << glGetString(GL_VERSION) << " | " << glGetString(GL_RENDERER) << '\n';

    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, keyCallback);
    if (!shotMode) {
        glfwSetCursorPosCallback(window, mouseCallback);
        glfwSetScrollCallback(window, scrollCallback);
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }

    int fbW, fbH;
    glfwGetFramebufferSize(window, &fbW, &fbH);
    glViewport(0, 0, fbW, fbH);

    // Depth testing: for every fragment the GPU compares its depth against the value already
    // stored in the depth buffer and keeps the fragment only if it is closer (GL_LESS).
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    {   // GL objects live in this scope so they are freed BEFORE the context is destroyed
    Shader shader(std::string(SHADER_DIR) + "/sphere.vert", std::string(SHADER_DIR) + "/sphere.frag");
    SphereMesh mesh(32, 64);

    std::cout << "Controls: WASD move, Q/E down/up, mouse look, scroll zoom, R reset, P screenshot, Esc quit\n";

    double lastTime = glfwGetTime();
    int frames = 0;
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float dt = static_cast<float>(now - lastTime);
        lastTime = now;

        glfwPollEvents();
        if (!shotMode) processMovement(window, dt);

        // Clear BOTH the colour buffer and the depth buffer every frame
        glClearColor(scene::BACKGROUND.x, scene::BACKGROUND.y, scene::BACKGROUND.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glfwGetFramebufferSize(window, &fbW, &fbH);
        shader.use();
        shader.setMat4("uView", g_camera.view());
        shader.setMat4("uProjection", g_camera.projection(static_cast<float>(fbW) / static_cast<float>(fbH)));

        for (const auto& s : scene::SPHERES) {
            glm::mat4 model(1.0f);
            model = glm::translate(model, glm::vec3(s.center.x, s.center.y, s.center.z));
            model = glm::scale(model, glm::vec3(s.radius));
            shader.setMat4("uModel", model);
            shader.setVec3("uColor", glm::vec3(s.color.x, s.color.y, s.color.z));
            mesh.draw();
        }

        ++frames;
        if (shotMode && frames >= 3) {
            saveScreenshot(fbW, fbH, std::string(OUTPUT_DIR) + "/opengl_screenshot.png");
            break;
        }
        if (g_screenshotRequested) {
            saveScreenshot(fbW, fbH, std::string(OUTPUT_DIR) + "/opengl_screenshot.png");
            g_screenshotRequested = false;
        }
        glfwSwapBuffers(window);
    }
    }   // shader + mesh destroyed here, context still valid

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
