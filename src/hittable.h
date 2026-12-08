// hittable.h - the interface every object in the scene must follow.
// OOP topics: abstract class, pure virtual function, virtual destructor.
#pragma once

#include "ray.h"
#include "vec3.h"

class Material;   // declared here, defined in material.h

// Everything we need to know about the point where a ray hits something.
struct HitRecord {
    Point3 p;          // where the hit happened
    Vec3 normal;       // surface direction at that point (always points against the ray)
    double t = 0.0;    // how far along the ray
    double u = 0.0, v = 0.0;   // position on the surface (0..1), used to place picture textures
    bool frontFace = true;
    const Material* mat = nullptr;   // what the surface is made of

    void setFaceNormal(const Ray& r, const Vec3& outwardNormal) {
        frontFace = dot(r.direction(), outwardNormal) < 0;
        normal = frontFace ? outwardNormal : -outwardNormal;
    }
};

class Hittable {
public:
    virtual ~Hittable() {}   // virtual: deleting a Sphere through a Hittable* must run ~Sphere too

    // Pure virtual: Hittable itself has no shape, so it cannot answer this.
    // Every derived class (Sphere, Plane, Triangle, ...) must write its own version.
    virtual bool hit(const Ray& r, double tMin, double tMax, HitRecord& rec) const = 0;
};
