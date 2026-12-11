// Part B - CPU ray tracer.
//   raytracer            -> renders the shared scene to output/render.ppm
//   raytracer --bench    -> times the render for increasing numbers of spheres
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "scene.h"
#include "vec3.h"
#include "ray.h"
#include "sphere.h"
#include "camera.h"

#ifndef OUTPUT_DIR
#define OUTPUT_DIR "."
#endif

static Vec3 toVec3(const scene::Vec3f& v) { return {v.x, v.y, v.z}; }

// Build the spheres from the shared scene description
static std::vector<Sphere> loadSharedScene() {
    std::vector<Sphere> spheres;
    for (const auto& s : scene::SPHERES)
        spheres.emplace_back(toVec3(s.center), s.radius, toVec3(s.color));
    return spheres;
}

static Camera makeCamera(int width, int height) {
    const auto& c = scene::CAMERA;
    return Camera(toVec3(c.position), toVec3(c.target), toVec3(c.up), c.vfovDeg,
                  static_cast<double>(width) / height);
}

// Colour seen along one ray: colour of the CLOSEST intersected sphere,
// or the background colour if nothing is hit.
static Vec3 traceRay(const Ray& ray, const std::vector<Sphere>& spheres, const Vec3& background) {
    double closest = std::numeric_limits<double>::infinity();
    const Sphere* hitSphere = nullptr;

    for (const Sphere& s : spheres) {
        double t;
        if (s.intersect(ray, 1e-4, closest, t)) {   // only accept hits nearer than the best so far
            closest = t;
            hitSphere = &s;
        }
    }
    return hitSphere ? hitSphere->colour() : background;
}

// Render to an RGB8 buffer (row 0 = top)
static std::vector<std::uint8_t> render(const std::vector<Sphere>& spheres, const Camera& cam,
                                        int width, int height, const Vec3& background) {
    std::vector<std::uint8_t> img(static_cast<size_t>(width) * height * 3);
    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {
            const Ray ray = cam.getPixelRay(i, j, width, height);
            const Vec3 c = traceRay(ray, spheres, background);
            const size_t idx = (static_cast<size_t>(j) * width + i) * 3;
            img[idx + 0] = static_cast<std::uint8_t>(std::clamp(c.x, 0.0, 1.0) * 255.0 + 0.5);
            img[idx + 1] = static_cast<std::uint8_t>(std::clamp(c.y, 0.0, 1.0) * 255.0 + 0.5);
            img[idx + 2] = static_cast<std::uint8_t>(std::clamp(c.z, 0.0, 1.0) * 255.0 + 0.5);
        }
    }
    return img;
}

// Portable Pixmap, ASCII variant (P3)
static bool writePPM(const std::string& path, const std::vector<std::uint8_t>& img, int w, int h) {
    std::ofstream out(path);
    if (!out) return false;
    out << "P3\n" << w << ' ' << h << "\n255\n";
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            const size_t idx = (static_cast<size_t>(j) * w + i) * 3;
            out << int(img[idx]) << ' ' << int(img[idx + 1]) << ' ' << int(img[idx + 2]) << '\n';
        }
    }
    return static_cast<bool>(out);
}

// Scalability experiment for the report: render N random spheres, time each run
static void runBenchmark() {
    const int W = scene::IMAGE_WIDTH, H = scene::IMAGE_HEIGHT;
    const Vec3 bg = toVec3(scene::BACKGROUND);
    const Camera cam = makeCamera(W, H);

    std::mt19937 rng(42);   // fixed seed -> reproducible scenes
    std::uniform_real_distribution<double> px(-8, 8), py(-4, 4), pz(-25, 0), pr(0.2, 0.7), pc(0, 1);

    const std::vector<int> counts{3, 10, 50, 100, 500, 1000, 2000};
    std::ofstream csv(std::string(OUTPUT_DIR) + "/benchmark.csv");
    csv << "spheres,time_ms,ms_per_sphere\n";
    std::printf("Resolution %dx%d (%d primary rays)\n", W, H, W * H);
    std::printf("%10s %12s %16s\n", "spheres", "time (ms)", "ms / sphere");

    for (int n : counts) {
        std::vector<Sphere> spheres;
        for (int k = 0; k < n; ++k)
            spheres.emplace_back(Vec3(px(rng), py(rng), pz(rng)), pr(rng), Vec3(pc(rng), pc(rng), pc(rng)));

        const auto t0 = std::chrono::steady_clock::now();
        const auto img = render(spheres, cam, W, H, bg);
        const auto t1 = std::chrono::steady_clock::now();
        volatile std::uint8_t sink = img[0]; (void)sink;   // keep the render from being optimised away

        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        std::printf("%10d %12.2f %16.5f\n", n, ms, ms / n);
        csv << n << ',' << ms << ',' << ms / n << '\n';
    }
    std::printf("Saved %s/benchmark.csv\n", OUTPUT_DIR);
}

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--bench") == 0) {
        runBenchmark();
        return 0;
    }

    const int W = scene::IMAGE_WIDTH, H = scene::IMAGE_HEIGHT;
    const std::vector<Sphere> spheres = loadSharedScene();
    const Camera cam = makeCamera(W, H);

    const auto t0 = std::chrono::steady_clock::now();
    const auto img = render(spheres, cam, W, H, toVec3(scene::BACKGROUND));
    const auto t1 = std::chrono::steady_clock::now();

    const std::string path = argc > 1 ? argv[1] : std::string(OUTPUT_DIR) + "/render.ppm";
    if (!writePPM(path, img, W, H)) {
        std::cerr << "Failed to write " << path << '\n';
        return 1;
    }
    std::cout << "Rendered " << spheres.size() << " spheres at " << W << "x" << H << " in "
              << std::chrono::duration<double, std::milli>(t1 - t0).count() << " ms\n"
              << "Saved " << path << '\n';
    return 0;
}
