// vec3.h - 3D vector class template used for points, directions and colours.
// OOP topics: class template, encapsulation, operator overloading (member + non-member), friend function.
//
// Vec3T<T> works for any number type. The renderer uses Vec3T<double> (called Vec3);
// Vec3T<float> would halve the memory at the cost of precision.
#pragma once

#include <cmath>
#include <iostream>

#include "utils.h"

template <typename T>
class Vec3T {
public:
    using value_type = T;

    Vec3T() : e{0, 0, 0} {}
    Vec3T(T x, T y, T z) : e{x, y, z} {}

    T x() const { return e[0]; }
    T y() const { return e[1]; }
    T z() const { return e[2]; }

    // ---- member operators: the left operand is *this ----
    Vec3T operator-() const { return Vec3T(-e[0], -e[1], -e[2]); }
    T operator[](int i) const { return e[i]; }
    T& operator[](int i) { return e[i]; }

    Vec3T& operator+=(const Vec3T& v) {
        e[0] += v.e[0]; e[1] += v.e[1]; e[2] += v.e[2];
        return *this;
    }
    Vec3T& operator*=(T t) {
        e[0] *= t; e[1] *= t; e[2] *= t;
        return *this;
    }
    Vec3T& operator/=(T t) { return *this *= T(1) / t; }

    T lengthSquared() const { return e[0] * e[0] + e[1] * e[1] + e[2] * e[2]; }
    T length() const { return std::sqrt(lengthSquared()); }

    // True if the vector is almost zero in every direction.
    bool nearZero() const {
        const T s = T(1e-8);
        return std::fabs(e[0]) < s && std::fabs(e[1]) < s && std::fabs(e[2]) < s;
    }

    // friend: the left operand is std::ostream, so this cannot be a member function.
    template <typename U>
    friend std::ostream& operator<<(std::ostream& out, const Vec3T<U>& v);

private:
    T e[3];
};

// The renderer works in double precision. One class template, three readable names.
using Vec3 = Vec3T<double>;
using Point3 = Vec3;
using Colour = Vec3;

// ---- non-member operators: both operands are parameters ----
template <typename T>
std::ostream& operator<<(std::ostream& out, const Vec3T<T>& v) {
    return out << v.e[0] << ' ' << v.e[1] << ' ' << v.e[2];
}

template <typename T>
Vec3T<T> operator+(const Vec3T<T>& a, const Vec3T<T>& b) { return Vec3T<T>(a.x() + b.x(), a.y() + b.y(), a.z() + b.z()); }

template <typename T>
Vec3T<T> operator-(const Vec3T<T>& a, const Vec3T<T>& b) { return Vec3T<T>(a.x() - b.x(), a.y() - b.y(), a.z() - b.z()); }

template <typename T>
Vec3T<T> operator*(const Vec3T<T>& a, const Vec3T<T>& b) { return Vec3T<T>(a.x() * b.x(), a.y() * b.y(), a.z() * b.z()); }

// The scalar is written as "typename Vec3T<T>::value_type", so T is worked out from the vector only.
// Without this, int * Vec3T<double> would fail: the compiler would see T = int and T = double
// at the same time - the same conflicting-deduction error as smaller(5, 3.5).
template <typename T>
Vec3T<T> operator*(typename Vec3T<T>::value_type t, const Vec3T<T>& v) { return Vec3T<T>(t * v.x(), t * v.y(), t * v.z()); }

template <typename T>
Vec3T<T> operator*(const Vec3T<T>& v, typename Vec3T<T>::value_type t) { return t * v; }

template <typename T>
Vec3T<T> operator/(const Vec3T<T>& v, typename Vec3T<T>::value_type t) { return (T(1) / t) * v; }

template <typename T>
T dot(const Vec3T<T>& a, const Vec3T<T>& b) { return a.x() * b.x() + a.y() * b.y() + a.z() * b.z(); }

template <typename T>
Vec3T<T> cross(const Vec3T<T>& a, const Vec3T<T>& b) {
    return Vec3T<T>(a.y() * b.z() - a.z() * b.y(),
                    a.z() * b.x() - a.x() * b.z(),
                    a.x() * b.y() - a.y() * b.x());
}

template <typename T>
Vec3T<T> unitVector(const Vec3T<T>& v) { return v / v.length(); }

// ---- helpers used by the materials (double precision) ----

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
