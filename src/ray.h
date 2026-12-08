// ray.h - a ray is a starting point plus a direction: P(t) = origin + t * direction
// OOP topics: class template.
#pragma once

#include "vec3.h"

template <typename T>
class RayT {
public:
    RayT() {}
    RayT(const Vec3T<T>& origin, const Vec3T<T>& direction) : orig(origin), dir(direction) {}

    const Vec3T<T>& origin() const { return orig; }
    const Vec3T<T>& direction() const { return dir; }

    Vec3T<T> at(T t) const { return orig + t * dir; }

private:
    Vec3T<T> orig;
    Vec3T<T> dir;
};

using Ray = RayT<double>;
