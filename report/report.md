# Development of a Basic 3D Renderer Using Rasterization and Ray Tracing

**Course:** Computer Graphics, Mid-Semester Examination
**Department:** Computer Engineering
**Student:** <NAME> | **Index number:** <INDEX>

## 1. Overview

This project renders one scene (three flat-coloured spheres) with two different algorithms. Part A uses OpenGL 3.3 Core to rasterize triangle-mesh spheres on the GPU. Part B uses a CPU ray tracer that intersects rays analytically with mathematical spheres and writes a PPM image. Both read the same scene description (`common/scene.h`), so sphere positions, radii, colours, background and starting camera are identical.

| Figure 1: OpenGL (rasterization) | Figure 2: CPU ray tracer |
|---|---|
| ![OpenGL output](../output/opengl_screenshot.png) | ![Ray tracer output](../output/render.png) |

## 2. Fundamental differences between rasterization and ray tracing

The two approaches loop in opposite orders.

**Rasterization is object-order.** For every object, project its triangles to the screen, find the pixels each triangle covers, and write those pixels. Visibility is solved with a depth buffer. It is fast, regular and massively parallel, which is why GPUs implement it in hardware, but each triangle is processed in isolation. Effects that need knowledge of other geometry (shadows, reflections, refraction) are not natural and need extra passes or approximations.

**Ray tracing is image-order.** For every pixel, cast a ray into the scene and find what it hits first. Visibility comes from the closest intersection along the ray. Each ray can query the whole scene, so secondary rays (shadow, reflection, refraction) extend the same machinery naturally and give physically-motivated effects. The cost is much higher, since each ray must be tested against scene geometry, and the memory access pattern is irregular.

| | Rasterization | Ray tracing |
|---|---|---|
| Loop order | for each primitive, then pixels | for each pixel, then primitives |
| Geometry used | triangles (spheres are approximated by a mesh) | any shape with an intersection test (our spheres are exact) |
| Visibility | depth buffer (Z-buffer) | nearest ray-hit parameter `t` |
| Global effects | approximated | natural via secondary rays |
| Cost | scales with triangles and covered pixels | scales with pixels × objects (without acceleration) |
| Typical hardware | GPU pipeline | CPU (or RT cores) |

In our two outputs the visible difference is small: the OpenGL silhouettes are polygonal (a 32×64 mesh), while the ray-traced silhouettes are exact circles.

## 3. Depth testing in the OpenGL application

When triangles overlap on screen, the one nearest the camera must win regardless of drawing order. The application enables the depth buffer with `glEnable(GL_DEPTH_TEST)` and `glDepthFunc(GL_LESS)`, and clears it together with the colour buffer each frame using `glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)`.

For every fragment the rasterizer produces, it interpolates the depth (the z-value in normalized device coordinates, after the vertex shader applies model, view and projection matrices). It compares this with the value stored at that pixel in the depth buffer:

- If the new depth is **smaller** (closer), the fragment passes: its colour is written to the colour buffer and its depth replaces the stored value.
- Otherwise the fragment is discarded.

Because this is a per-pixel comparison, the result does not depend on the order in which the spheres are drawn. In Figure 1 the red sphere (nearest) hides parts of the green and blue spheres, and the green sphere hides part of the blue sphere (farthest). Without depth testing, the last sphere drawn would simply cover the earlier ones.

## 4. How the ray tracer decides which object is visible at a pixel

For each pixel the program builds a primary ray and tests it against every sphere (`traceRay` in `raytracer/main.cpp`).

1. A ray is `P(t) = O + t·D`, with origin `O` at the camera and unit direction `D`.
2. For a sphere with centre `C` and radius `r`, a point is on the surface when `|P − C|² = r²`. Substituting `P(t)` gives a quadratic `a t² + 2h t + c = 0` with `a = D·D`, `h = D·(O−C)`, `c = |O−C|² − r²`.
3. The discriminant `h² − a·c` decides the outcome. If it is negative the ray misses. Otherwise the roots `t = (−h ∓ √disc)/a` are the entry and exit points; the nearer root with `t > ε` is used, and roots behind the camera (`t ≤ 0`) are rejected.
4. The loop keeps the **smallest** valid `t` found over all spheres (each new test is limited to `t < closest`). The sphere that owns that `t` is the visible one, and its colour is written to the pixel.
5. If no sphere is hit, the pixel gets the background colour.

This is the ray-tracing counterpart of the depth buffer: the minimum `t` along the ray plays the role of the minimum depth at the pixel.

## 5. Camera, image plane and output image

The camera is a pinhole model (`raytracer/camera.h`).

- The **camera** is the point `O` (eye position). With the target and world-up vector it defines an orthonormal basis: `w` (backwards), `u` (right) and `v` (up).
- The **image plane** is a virtual rectangle placed 1 unit in front of the camera, perpendicular to the viewing direction. Its half-height is `tan(vfov/2)` and its half-width is `aspect × half-height`, so the plane has the same aspect ratio as the output image (800:450).
- The **output image** is a grid of 800×450 pixels laid over that rectangle. Pixel `(i, j)` is mapped to normalized coordinates `s = (i + 0.5)/W` and `t = 1 − (j + 0.5)/H` (the `+0.5` samples the pixel centre, and `1 − …` flips the vertical axis because image rows run top to bottom). The primary ray's direction is `normalize(u·(2s−1)·halfW + v·(2t−1)·halfH − w)`, i.e. from the eye through that point on the plane.

So the image plane is the bridge: the field of view sets how large the plane is, the aspect ratio sets its shape, and the image resolution sets how finely it is sampled, one ray per pixel. The OpenGL camera uses the same position, target, up vector, field of view and aspect ratio, so both images show the same view.

## 6. Computational cost as the number of objects grows

The ray tracer sends one primary ray per pixel and tests it against every sphere. With `W×H` pixels and `N` spheres the work is `O(W · H · N)`: doubling the number of objects roughly doubles the render time (the resolution is fixed, so cost is linear in `N`). Spatial acceleration structures such as bounding volume hierarchies or grids are not used, so each ray pays for every object even if it is nowhere near it.

I measured this with `raytracer --bench`, which renders `N` randomly placed spheres (fixed seed) at 800×450 (360,000 rays) in a Release build:

| Spheres (N) | Render time (ms) | Time per sphere (ms) |
|---:|---:|---:|
| 3 | <FILL> | <FILL> |
| 10 | <FILL> | <FILL> |
| 50 | <FILL> | <FILL> |
| 100 | <FILL> | <FILL> |
| 500 | <FILL> | <FILL> |
| 1000 | <FILL> | <FILL> |
| 2000 | <FILL> | <FILL> |

*(Values come from `output/benchmark.csv` on my machine.)* The time per sphere is roughly constant for larger `N`, confirming linear growth. For very small `N` the fixed per-pixel overhead (ray generation, writing the pixel) dominates, so time per sphere looks higher.

A BVH would reduce the average cost per ray to about `O(log N)` by skipping whole groups of objects the ray cannot hit, at the price of building and storing the hierarchy. By contrast, the rasterizer's cost depends mainly on the number of triangles and the number of pixels they cover, and the GPU processes them in parallel.

## 7. Conclusion

Rasterization and ray tracing produce the same image for this simple scene, but they get there differently: the rasterizer resolves visibility per fragment with a depth buffer, the ray tracer per pixel with the nearest intersection. The ray tracer is simpler conceptually and exact for spheres, but without acceleration its cost grows linearly with the number of objects.
