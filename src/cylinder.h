// cylinder.h - an upright cylinder with flat caps, derived from Hittable.
// Added after the renderer was finished: one new class plus one loader line, nothing else changed.
#pragma once

#include <cmath>
#include <utility>

#include "hittable.h"

class Cylinder : public Hittable {
public:
    // base = centre of the bottom cap; the cylinder stands straight up from there.
    Cylinder(const Point3& base, double radius, double height, const Material* mat)
        : base(base), radius(radius), height(height), mat(mat) {}

    bool hit(const Ray& r, double tMin, double tMax, HitRecord& rec) const override {
        bool found = false;
        double closest = tMax;

        // Side wall: in the x-z plane the cylinder is a circle, so (x-cx)^2 + (z-cz)^2 = r^2.
        double ox = r.origin().x() - base.x(), oz = r.origin().z() - base.z();
        double dx = r.direction().x(), dz = r.direction().z();
        double a = dx * dx + dz * dz;
        if (a > 1e-12) {
            double h = ox * dx + oz * dz;
            double c = ox * ox + oz * oz - radius * radius;
            double disc = h * h - a * c;
            if (disc >= 0) {
                double s = std::sqrt(disc);
                for (double t : {(-h - s) / a, (-h + s) / a}) {
                    if (t <= tMin || t >= closest) continue;
                    double y = r.origin().y() + t * r.direction().y() - base.y();
                    if (y < 0 || y > height) continue;          // above or below the wall
                    Point3 p = r.at(t);
                    closest = t;
                    found = true;
                    rec.t = t;
                    rec.p = p;
                    rec.setFaceNormal(r, Vec3(p.x() - base.x(), 0, p.z() - base.z()) / radius);
                    rec.u = (std::atan2(p.z() - base.z(), p.x() - base.x()) + 3.14159265358979) / (2 * 3.14159265358979);
                    rec.v = y / height;
                    break;
                }
            }
        }

        // Two flat caps: hit the plane y = bottom or y = top, then check we are inside the circle.
        found |= hitCap(r, tMin, closest, base.y(), Vec3(0, -1, 0), rec);
        found |= hitCap(r, tMin, closest, base.y() + height, Vec3(0, 1, 0), rec);
        if (found) rec.mat = mat;
        return found;
    }

private:
    Point3 base;
    double radius, height;
    const Material* mat;

    bool hitCap(const Ray& r, double tMin, double& closest, double y, const Vec3& outward, HitRecord& rec) const {
        double dy = r.direction().y();
        if (std::fabs(dy) < 1e-12) return false;
        double t = (y - r.origin().y()) / dy;
        if (t <= tMin || t >= closest) return false;
        Point3 p = r.at(t);
        double ex = p.x() - base.x(), ez = p.z() - base.z();
        if (ex * ex + ez * ez > radius * radius) return false;
        closest = t;
        rec.t = t;
        rec.p = p;
        rec.setFaceNormal(r, outward);
        return true;
    }
};

// cone: an upright cone with its point on top and a flat circular base.
class Cone : public Hittable {
public:
    Cone(const Point3& base, double radius, double height, const Material* mat)
        : base(base), radius(radius), height(height), mat(mat) {}

    bool hit(const Ray& r, double tMin, double tMax, HitRecord& rec) const override {
        bool found = false;
        double closest = tMax;

        // Side: at height y the circle's radius shrinks to k * (distance below the tip), k = r / h.
        // (x-cx)^2 + (z-cz)^2 = k^2 (tipY - y)^2 is again a quadratic in t.
        double k2 = (radius / height) * (radius / height);
        double tipY = base.y() + height;
        double ox = r.origin().x() - base.x(), oz = r.origin().z() - base.z();
        double oy = tipY - r.origin().y();
        double dx = r.direction().x(), dy = r.direction().y(), dz = r.direction().z();
        double a = dx * dx + dz * dz - k2 * dy * dy;
        double h = ox * dx + oz * dz + k2 * oy * dy;
        double c = ox * ox + oz * oz - k2 * oy * oy;
        if (std::fabs(a) > 1e-12) {
            double disc = h * h - a * c;
            if (disc >= 0) {
                double s = std::sqrt(disc);
                double t1 = (-h - s) / a, t2 = (-h + s) / a;
                if (t1 > t2) std::swap(t1, t2);
                for (double t : {t1, t2}) {
                    if (t <= tMin || t >= closest) continue;
                    Point3 p = r.at(t);
                    double below = tipY - p.y();
                    if (below < 0 || below > height) continue;   // the mirror-image cone above the tip
                    double px = p.x() - base.x(), pz = p.z() - base.z();
                    closest = t;
                    found = true;
                    rec.t = t;
                    rec.p = p;
                    rec.setFaceNormal(r, unitVector(Vec3(px, k2 * below, pz)));
                    break;
                }
            }
        }

        // Flat base.
        double dyRay = r.direction().y();
        if (std::fabs(dyRay) > 1e-12) {
            double t = (base.y() - r.origin().y()) / dyRay;
            if (t > tMin && t < closest) {
                Point3 p = r.at(t);
                double ex = p.x() - base.x(), ez = p.z() - base.z();
                if (ex * ex + ez * ez <= radius * radius) {
                    closest = t;
                    found = true;
                    rec.t = t;
                    rec.p = p;
                    rec.setFaceNormal(r, Vec3(0, -1, 0));
                }
            }
        }
        if (found) rec.mat = mat;
        return found;
    }

private:
    Point3 base;
    double radius, height;
    const Material* mat;
};
