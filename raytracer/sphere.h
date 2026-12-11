// sphere.h - sphere primitive with analytical ray intersection.
#pragma once
#include <cmath>
#include "ray.h"
#include "vec3.h"

class Sphere {
public:
    Sphere(const Vec3& centre, double radius, const Vec3& colour)
        : centre_(centre), radius_(radius), colour_(colour) {}

    const Vec3& centre() const { return centre_; }
    double      radius() const { return radius_; }
    const Vec3& colour() const { return colour_; }

    // Analytical ray-sphere intersection.
    //
    // A point P is on the sphere when |P - C|^2 = r^2. Substituting P = O + tD:
    //     (D.D) t^2 + 2 D.(O-C) t + (O-C).(O-C) - r^2 = 0       (a t^2 + 2 h t + c = 0)
    // discriminant = h^2 - a*c
    //     < 0  -> ray misses the sphere
    //     >= 0 -> two roots t = (-h -/+ sqrt(disc)) / a
    // We want the NEAREST root inside (tMin, tMax). Roots with t <= 0 are behind
    // the ray origin and are rejected.
    bool intersect(const Ray& ray, double tMin, double tMax, double& tHit) const {
        const Vec3   oc = ray.origin() - centre_;
        const double a  = dot(ray.direction(), ray.direction());
        const double h  = dot(oc, ray.direction());
        const double c  = dot(oc, oc) - radius_ * radius_;

        const double disc = h * h - a * c;
        if (disc < 0.0) return false;               // no real roots: miss

        const double sq = std::sqrt(disc);
        double t = (-h - sq) / a;                   // nearer root first
        if (t <= tMin || t >= tMax) {
            t = (-h + sq) / a;                      // otherwise try the farther root
            if (t <= tMin || t >= tMax) return false;
        }
        tHit = t;
        return true;
    }

private:
    Vec3   centre_;
    double radius_;
    Vec3   colour_;
};
