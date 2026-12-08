// sphere.h - a sphere, derived from Hittable.
#pragma once

#include <cmath>

#include "hittable.h"
#include "utils.h"

class Sphere : public Hittable {
public:
    Sphere(const Point3& centre, double radius, const Material* mat)
        : centre(centre), radius(radius < 0 ? 0 : radius), mat(mat) {}

    // Ray P(t) = A + t*b hits the sphere when |P(t) - C|^2 = r^2.
    // Expanding gives a quadratic in t:  a t^2 + 2h t + c = 0  (using h = b/2 to simplify).
    bool hit(const Ray& r, double tMin, double tMax, HitRecord& rec) const override {
        Vec3 oc = centre - r.origin();
        double a = r.direction().lengthSquared();
        double h = dot(r.direction(), oc);
        double c = oc.lengthSquared() - radius * radius;

        double discriminant = h * h - a * c;
        if (discriminant < 0) return false;          // < 0: the ray misses

        double sqrtd = std::sqrt(discriminant);

        // Take the nearest root that lies inside the allowed range.
        double root = (h - sqrtd) / a;
        if (root <= tMin || root >= tMax) {
            root = (h + sqrtd) / a;
            if (root <= tMin || root >= tMax) return false;
        }

        rec.t = root;
        rec.p = r.at(root);
        Vec3 outward = (rec.p - centre) / radius;
        rec.setFaceNormal(r, outward);
        // Like a globe: u goes around (longitude), v goes from bottom to top (latitude).
        rec.u = (std::atan2(-outward.z(), outward.x()) + PI) / (2 * PI);
        rec.v = std::acos(-outward.y()) / PI;
        rec.mat = mat;
        return true;
    }

private:
    Point3 centre;
    double radius;
    const Material* mat;
};
