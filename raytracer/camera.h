// camera.h - pinhole camera that generates one primary ray per pixel.
//
// Geometry: the camera sits at 'position' looking at 'target'. An image plane
// is placed 1 unit in front of the camera, perpendicular to the view direction.
// Its half-height is tan(vfov/2) and its half-width is aspect * half-height, so
// the plane's shape matches the output image (width : height).
// Pixel (i, j) maps to a point on that plane; the primary ray goes from the
// camera position through that point.
#pragma once
#include <cmath>
#include "ray.h"
#include "vec3.h"

class Camera {
public:
    Camera(const Vec3& position, const Vec3& target, const Vec3& worldUp,
           double vfovDegrees, double aspect)
        : pos_(position) {
        const double kPi = 3.14159265358979323846;
        const double halfH = std::tan(vfovDegrees * kPi / 180.0 / 2.0);
        halfW_ = aspect * halfH;
        halfH_ = halfH;

        // Orthonormal camera basis: w points backwards, u right, v up
        w_ = normalize(position - target);
        u_ = normalize(cross(worldUp, w_));
        v_ = cross(w_, u_);
    }

    // s, t in [0,1]: s runs left->right, t runs bottom->top across the image plane
    Ray getRay(double s, double t) const {
        const Vec3 dir = u_ * ((2.0 * s - 1.0) * halfW_)
                       + v_ * ((2.0 * t - 1.0) * halfH_)
                       - w_;                         // image plane is 1 unit ahead
        return Ray(pos_, normalize(dir));
    }

    // Primary ray through the centre of pixel (i, j); j = 0 is the TOP row
    Ray getPixelRay(int i, int j, int width, int height) const {
        const double s = (i + 0.5) / width;
        const double t = 1.0 - (j + 0.5) / height;   // flip: image rows go top->bottom
        return getRay(s, t);
    }

private:
    Vec3   pos_, u_, v_, w_;
    double halfW_{1}, halfH_{1};
};
