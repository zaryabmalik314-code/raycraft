// plane.h - an infinite flat surface, derived from Hittable.
#pragma once

#include <cmath>

#include "hittable.h"

class Plane : public Hittable {
public:
    // A plane is any point on it plus the direction it faces.
    Plane(const Point3& point, const Vec3& normal) : point(point), normal(unitVector(normal)) {}

    // Points X on the plane satisfy  (X - point) . normal = 0.
    // Put in X = A + t*b and solve for t.
    bool hit(const Ray& r, double tMin, double tMax, HitRecord& rec) const override {
        double denom = dot(normal, r.direction());
        if (std::fabs(denom) < 1e-8) return false;   // ray runs parallel to the plane

        double t = dot(point - r.origin(), normal) / denom;
        if (t <= tMin || t >= tMax) return false;

        rec.t = t;
        rec.p = r.at(t);
        rec.setFaceNormal(r, normal);
        return true;
    }

private:
    Point3 point;
    Vec3 normal;
};
