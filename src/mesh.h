// mesh.h - shapes with flat faces (cube, pyramid, tetrahedron, gem, prism), built from triangles.
// OOP topics: composition (a Mesh HAS triangles), static "factory" functions, derived from Hittable.
#pragma once

#include <cmath>
#include <utility>
#include <vector>

#include "hittable.h"
#include "triangle.h"
#include "utils.h"

class Mesh : public Hittable {
public:
    // ---- factories: each builds one shape standing on the point "base", turned by "yaw" degrees ----
    static Mesh* cube(const Point3& base, double size, double yaw, const Material* mat) {
        double s = size / 2;
        std::vector<Point3> v = {{-s, 0, -s}, {s, 0, -s}, {s, 0, s}, {-s, 0, s},
                                 {-s, size, -s}, {s, size, -s}, {s, size, s}, {-s, size, s}};
        return new Mesh(v, {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}}, base, yaw, mat);
    }
    // A box of any width, height and depth (for walls and buildings), not turned.
    static Mesh* box(const Point3& lo, const Point3& hi, const Material* mat) {
        Point3 base((lo.x() + hi.x()) / 2, lo.y(), (lo.z() + hi.z()) / 2);
        double w = (hi.x() - lo.x()) / 2, h = hi.y() - lo.y(), d = (hi.z() - lo.z()) / 2;
        std::vector<Point3> v = {{-w, 0, -d}, {w, 0, -d}, {w, 0, d}, {-w, 0, d},
                                 {-w, h, -d}, {w, h, -d}, {w, h, d}, {-w, h, d}};
        return new Mesh(v, {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}}, base, 0, mat);
    }
    static Mesh* pyramid(const Point3& base, double size, double yaw, const Material* mat) {
        double s = size / 2;
        std::vector<Point3> v = {{-s, 0, -s}, {s, 0, -s}, {s, 0, s}, {-s, 0, s}, {0, size * 0.85, 0}};
        return new Mesh(v, {{0, 1, 2, 3}, {0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}}, base, yaw, mat);
    }
    static Mesh* tetrahedron(const Point3& base, double size, double yaw, const Material* mat) {
        double r = size * 0.577;   // corner distance of an equilateral triangle with side "size"
        std::vector<Point3> v;
        for (int i = 0; i < 3; i++) {
            double a = degreesToRadians(90 + 120 * i);
            v.push_back(Point3(r * std::cos(a), 0, r * std::sin(a)));
        }
        v.push_back(Point3(0, size * 0.816, 0));
        return new Mesh(v, {{0, 1, 2}, {0, 1, 3}, {1, 2, 3}, {2, 0, 3}}, base, yaw, mat);
    }
    static Mesh* gem(const Point3& base, double size, double yaw, const Material* mat) {   // octahedron
        double s = size / 2;
        std::vector<Point3> v = {{s, s, 0}, {0, s, s}, {-s, s, 0}, {0, s, -s}, {0, size, 0}, {0, 0, 0}};
        return new Mesh(v, {{0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}, {0, 1, 5}, {1, 2, 5}, {2, 3, 5}, {3, 0, 5}}, base, yaw, mat);
    }
    static Mesh* prism(const Point3& base, double size, double yaw, const Material* mat) {   // triangular, lying down
        double s = size / 2, h = size * 0.866;
        std::vector<Point3> v = {{-s, 0, -s}, {s, 0, -s}, {0, h, -s}, {-s, 0, s}, {s, 0, s}, {0, h, s}};
        return new Mesh(v, {{0, 1, 2}, {3, 4, 5}, {0, 1, 4, 3}, {1, 2, 5, 4}, {2, 0, 3, 5}}, base, yaw, mat);
    }

    bool hit(const Ray& r, double tMin, double tMax, HitRecord& rec) const override {
        if (!mayHit(r, tMax)) return false;   // quick test against a sphere around the whole shape
        bool found = false;
        double closest = tMax;
        for (const Triangle& tri : triangles) {
            if (tri.hit(r, tMin, closest, rec)) {
                found = true;
                closest = rec.t;
            }
        }
        return found;
    }

private:
    std::vector<Triangle> triangles;
    Point3 centre;
    double boundRadius = 0;

    // Corners are given around (0,0,0); they are turned by yaw and moved to base.
    // Each face is a list of corner numbers; faces with 4 corners are split into 2 triangles.
    Mesh(const std::vector<Point3>& corners, const std::vector<std::vector<int>>& faces,
         const Point3& base, double yawDegrees, const Material* mat) {
        double a = degreesToRadians(yawDegrees), ca = std::cos(a), sa = std::sin(a);
        std::vector<Point3> v;
        for (const Point3& p : corners)
            v.push_back(base + Vec3(p.x() * ca - p.z() * sa, p.y(), p.x() * sa + p.z() * ca));

        centre = Point3(0, 0, 0);
        for (const Point3& p : v) centre += p;
        centre /= static_cast<double>(v.size());
        for (const Point3& p : v) boundRadius = std::fmax(boundRadius, (p - centre).length());

        for (const std::vector<int>& f : faces) {
            for (std::size_t i = 1; i + 1 < f.size(); i++) {
                Point3 p0 = v[f[0]], p1 = v[f[i]], p2 = v[f[i + 1]];
                // Corners must go anticlockwise seen from outside, so the normal points outwards
                // (glass needs to know whether a ray is entering or leaving).
                Vec3 n = cross(p1 - p0, p2 - p0);
                if (dot(n, p0 - centre) < 0) std::swap(p1, p2);
                triangles.emplace_back(p0, p1, p2, mat);
            }
        }
    }

    bool mayHit(const Ray& r, double tMax) const {
        Vec3 oc = centre - r.origin();
        double a = r.direction().lengthSquared();
        double h = dot(r.direction(), oc);
        double c = oc.lengthSquared() - boundRadius * boundRadius;
        double disc = h * h - a * c;
        if (disc < 0) return false;
        return (h + std::sqrt(disc)) / a > 0 && (h - std::sqrt(disc)) / a < tMax;
    }
};
