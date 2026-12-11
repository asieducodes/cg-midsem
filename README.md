# Basic 3D Renderer: Rasterization (OpenGL) and Ray Tracing (CPU)

Computer Graphics mid-semester project, Department of Computer Engineering.

Two renderers draw the **same** 3D scene (three flat-coloured spheres):

| Part | Program | Technique | Output |
|------|---------|-----------|--------|
| A | `opengl_renderer` | OpenGL 3.3 Core rasterization (triangle-mesh spheres, GLSL shaders, depth test, free-look camera) | `output/opengl_screenshot.png` |
| B | `raytracer` | CPU ray tracer (analytical ray-sphere intersection) | `output/render.ppm` |
| C | - | Technical report | `report/report.md` |

## Project structure

```
cg-midsem/
├── CMakeLists.txt
├── common/scene.h            shared scene: spheres, camera, background (single source of truth)
├── opengl/                   Part A
│   ├── main.cpp              window, input, render loop, depth test, screenshot
│   ├── camera.h              FPS camera (WASD + mouse)
│   ├── sphere_mesh.h         UV-sphere triangle mesh (VAO/VBO/EBO)
│   ├── shader.h              shader compile/link helper
│   ├── shaders/              sphere.vert, sphere.frag
│   ├── glad/                 pre-generated GLAD loader (GL 3.3 Core)
│   └── third_party/          stb_image_write.h (PNG screenshots)
├── raytracer/                Part B
│   ├── main.cpp              render loop, PPM writer, benchmark mode
│   ├── vec3.h  ray.h  sphere.h  camera.h
├── output/                   render.ppm, render.png, opengl_screenshot.png
└── report/report.md          Part C
```

## Build

Requirements: CMake >= 3.20, a C++17 compiler (Visual Studio 2022+ / GCC / Clang), an OpenGL 3.3-capable GPU.
The first configure downloads GLFW and GLM (internet needed once).

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Executables (Visual Studio generator): `build\raytracer\Release\raytracer.exe` and
`build\opengl\Release\opengl_renderer.exe`
(single-config generators such as Ninja/Make: `build/raytracer/raytracer`, `build/opengl/opengl_renderer`).

## Run

```powershell
# Part B - writes output\render.ppm
.\build\raytracer\Release\raytracer.exe

# Part B - scaling experiment for the report, writes output\benchmark.csv
.\build\raytracer\Release\raytracer.exe --bench

# Part A - interactive window
.\build\opengl\Release\opengl_renderer.exe

# Part A - save the start-pose screenshot automatically and exit
.\build\opengl\Release\opengl_renderer.exe --shot
```

### OpenGL controls

| Input | Action |
|-------|--------|
| W / A / S / D | move forward / left / backward / right |
| Q / E | move down / up |
| Mouse | look around (yaw / pitch) |
| Scroll | zoom (change field of view) |
| R | reset camera to the shared start pose |
| P | save `output/opengl_screenshot.png` |
| Esc | quit |

## The shared scene

`common/scene.h` holds the sphere centres, radii, colours, background colour, camera pose,
field of view and image size. Both programs include it, so changing the scene there changes
both outputs consistently. The OpenGL camera starts at the same pose the ray tracer uses.

| Sphere | Centre | Radius | Colour (RGB) |
|--------|--------|--------|--------------|
| Red | (-0.9, 0.0, 0.0) | 1.0 | (0.90, 0.15, 0.15) |
| Green | (1.0, 0.2, -1.2) | 1.1 | (0.15, 0.75, 0.20) |
| Blue | (0.3, 0.9, -3.5) | 1.8 | (0.15, 0.30, 0.95) |

Camera: position (0, 0.8, 5), looking at (0, 0, -1), vertical FOV 60°, 800×450 (16:9).

## Outputs

- `output/opengl_screenshot.png` - rasterized scene
- `output/render.ppm` (and `render.png`, a PNG copy for easy viewing) - ray-traced scene

## Report

See `report/report.md`.
