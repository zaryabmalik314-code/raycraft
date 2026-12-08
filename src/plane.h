// plane.h - an infinite flat surface, derived from Hittable.
#pragma once

#include <cmath>

#include "hittable.h"

class Plane : public Hittable {
public:
    // A plane is any point on it plus the direction it faces.
    Plane(const Point3& point, const Vec3& normal, const Material* mat)
        : point(point), normal(unitVector(normal)), mat(mat) {}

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
        rec.u = rec.p.x() / 4.0;   // a picture repeats every 4 units across the floor
        rec.v = rec.p.z() / 4.0;
        rec.mat = mat;
        return true;
    }

private:
    Point3 point;
    Vec3 normal;
    const Material* mat;
};
