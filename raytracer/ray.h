// ray.h - a ray P(t) = origin + t * direction, t >= 0
#pragma once
#include "vec3.h"

class Ray {
public:
    Ray() = default;
    Ray(const Vec3& origin, const Vec3& direction) : orig(origin), dir(direction) {}

    const Vec3& origin()    const { return orig; }
    const Vec3& direction() const { return dir; }

    // Point along the ray at parameter t
    Vec3 at(double t) const { return orig + dir * t; }

private:
    Vec3 orig;
    Vec3 dir;
};
