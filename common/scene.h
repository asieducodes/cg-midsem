// scene.h - the single source of truth for BOTH renderers.
// Part A (OpenGL) and Part B (ray tracer) read the same spheres and camera,
// so the two outputs depict exactly the same 3D scene.
// Plain structs only: no OpenGL / GLM dependency, so the ray tracer stays standalone.
#pragma once
#include <array>

namespace scene {

struct Vec3f { float x, y, z; };

struct SphereData {
    Vec3f center;
    float radius;
    Vec3f color;   // flat RGB, each channel in [0, 1]
};

struct CameraData {
    Vec3f position;
    Vec3f target;     // point the camera looks at
    Vec3f up;         // world up
    float vfovDeg;    // vertical field of view in degrees
};

// Output image / window size (16:9)
inline constexpr int   IMAGE_WIDTH  = 800;
inline constexpr int   IMAGE_HEIGHT = 450;
inline constexpr float ASPECT = static_cast<float>(IMAGE_WIDTH) / static_cast<float>(IMAGE_HEIGHT);

// Background colour (used as clear colour in OpenGL and as miss colour in the ray tracer)
inline constexpr Vec3f BACKGROUND{0.10f, 0.12f, 0.16f};

// Starting camera pose (the ray tracer renders from here; OpenGL starts here and
// the 'R' key resets to it)
inline constexpr CameraData CAMERA{
    /*position*/ { 0.0f, 0.8f, 5.0f},
    /*target  */ { 0.0f, 0.0f,-1.0f},
    /*up      */ { 0.0f, 1.0f, 0.0f},
    /*vfov    */ 60.0f
};

// Three spheres: distinct colours, distinct positions, and overlapping in screen
// space so that depth testing / closest-hit selection is visible in the output.
inline constexpr std::array<SphereData, 3> SPHERES{{
    //  centre                  radius  colour (R,G,B)
    {{-0.9f, 0.0f,  0.0f},      1.0f,  {0.90f, 0.15f, 0.15f}},  // red   (nearest)
    {{ 1.0f, 0.2f, -1.2f},      1.1f,  {0.15f, 0.75f, 0.20f}},  // green (middle)
    {{ 0.3f, 0.9f, -3.5f},      1.8f,  {0.15f, 0.30f, 0.95f}},  // blue  (far, large)
}};

} // namespace scene
