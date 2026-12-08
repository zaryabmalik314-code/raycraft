// triangle.h - a flat triangle given by three corners, derived from Hittable.
#pragma once

#include <cmath>

#include "hittable.h"

class Triangle : public Hittable {
public:
    Triangle(const Point3& a, const Point3& b, const Point3& c, const Material* mat)
        : a(a), b(b), c(c), mat(mat) {}

    // Moller-Trumbore: finds where the ray meets the triangle's plane and checks
    // that the point lies inside all three edges, in one pass.
    bool hit(const Ray& r, double tMin, double tMax, HitRecord& rec) const override {
        Vec3 edge1 = b - a;
        Vec3 edge2 = c - a;

        Vec3 pvec = cross(r.direction(), edge2);
        double det = dot(edge1, pvec);
        if (std::fabs(det) < 1e-8) return false;   // ray parallel to the triangle
        double invDet = 1.0 / det;

        Vec3 tvec = r.origin() - a;
        double u = dot(tvec, pvec) * invDet;
        if (u < 0.0 || u > 1.0) return false;

        Vec3 qvec = cross(tvec, edge1);
        double v = dot(r.direction(), qvec) * invDet;
        if (v < 0.0 || u + v > 1.0) return false;

        double t = dot(edge2, qvec) * invDet;
        if (t <= tMin || t >= tMax) return false;

        rec.t = t;
        rec.p = r.at(t);
        rec.setFaceNormal(r, unitVector(cross(edge1, edge2)));
        rec.mat = mat;
        return true;
    }

private:
    Point3 a, b, c;
    const Material* mat;
};
