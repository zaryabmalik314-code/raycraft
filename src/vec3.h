// vec3.h - 3D vector class used for points, directions and colours.
// OOP topics: encapsulation, operator overloading (member + non-member), friend function.
#pragma once

#include <cmath>
#include <iostream>

#include "utils.h"

class Vec3 {
public:
    Vec3() : e{0.0, 0.0, 0.0} {}
    Vec3(double x, double y, double z) : e{x, y, z} {}

    double x() const { return e[0]; }
    double y() const { return e[1]; }
    double z() const { return e[2]; }

    // ---- member operators: the left operand is *this ----
    Vec3 operator-() const { return Vec3(-e[0], -e[1], -e[2]); }
    double operator[](int i) const { return e[i]; }
    double& operator[](int i) { return e[i]; }

    Vec3& operator+=(const Vec3& v) {
        e[0] += v.e[0]; e[1] += v.e[1]; e[2] += v.e[2];
        return *this;
    }
    Vec3& operator*=(double t) {
        e[0] *= t; e[1] *= t; e[2] *= t;
        return *this;
    }
    Vec3& operator/=(double t) { return *this *= 1.0 / t; }

    double lengthSquared() const { return e[0] * e[0] + e[1] * e[1] + e[2] * e[2]; }
    double length() const { return std::sqrt(lengthSquared()); }

    // True if the vector is almost zero in every direction.
    bool nearZero() const {
        const double s = 1e-8;
        return std::fabs(e[0]) < s && std::fabs(e[1]) < s && std::fabs(e[2]) < s;
    }

    // friend: the left operand is std::ostream, so this cannot be a member of Vec3
    friend std::ostream& operator<<(std::ostream& out, const Vec3& v);

private:
    double e[3];
};

// Same class, three meanings - aliases keep the code readable.
using Point3 = Vec3;
using Colour = Vec3;

// ---- non-member operators: both operands are parameters ----
inline std::ostream& operator<<(std::ostream& out, const Vec3& v) {
    return out << v.e[0] << ' ' << v.e[1] << ' ' << v.e[2];
}

inline Vec3 operator+(const Vec3& a, const Vec3& b) { return Vec3(a.x() + b.x(), a.y() + b.y(), a.z() + b.z()); }
inline Vec3 operator-(const Vec3& a, const Vec3& b) { return Vec3(a.x() - b.x(), a.y() - b.y(), a.z() - b.z()); }
inline Vec3 operator*(const Vec3& a, const Vec3& b) { return Vec3(a.x() * b.x(), a.y() * b.y(), a.z() * b.z()); }
inline Vec3 operator*(double t, const Vec3& v) { return Vec3(t * v.x(), t * v.y(), t * v.z()); }
inline Vec3 operator*(const Vec3& v, double t) { return t * v; }
inline Vec3 operator/(const Vec3& v, double t) { return (1.0 / t) * v; }

inline double dot(const Vec3& a, const Vec3& b) { return a.x() * b.x() + a.y() * b.y() + a.z() * b.z(); }

inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3(a.y() * b.z() - a.z() * b.y(),
                a.z() * b.x() - a.x() * b.z(),
                a.x() * b.y() - a.y() * b.x());
}

inline Vec3 unitVector(const Vec3& v) { return v / v.length(); }

// ---- helpers used by the materials ----

inline Vec3 randomVec(double lo, double hi) {
    return Vec3(randomDouble(lo, hi), randomDouble(lo, hi), randomDouble(lo, hi));
}

// Random direction, evenly spread over a sphere.
inline Vec3 randomUnitVector() {
    while (true) {
        Vec3 p = randomVec(-1, 1);
        double lensq = p.lengthSquared();
        if (lensq > 1e-160 && lensq <= 1) return p / std::sqrt(lensq);
    }
}

// Random point inside a flat disk of radius 1 (used for the lens blur).
inline Vec3 randomInUnitDisk() {
    while (true) {
        Vec3 p(randomDouble(-1, 1), randomDouble(-1, 1), 0);
        if (p.lengthSquared() < 1) return p;
    }
}

// Mirror reflection:  r = d - 2(d.n)n
inline Vec3 reflect(const Vec3& d, const Vec3& n) { return d - 2 * dot(d, n) * n; }

// Refraction (Snell's law) for a unit direction uv hitting a surface with normal n.
inline Vec3 refract(const Vec3& uv, const Vec3& n, double etaRatio) {
    double cosTheta = std::fmin(dot(-uv, n), 1.0);
    Vec3 outPerp = etaRatio * (uv + cosTheta * n);
    Vec3 outParallel = -std::sqrt(std::fabs(1.0 - outPerp.lengthSquared())) * n;
    return outPerp + outParallel;
}
