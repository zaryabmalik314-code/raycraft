// scene.h - holds every object in one list of base-class pointers.
// OOP topics: run-time polymorphism, inheritance (a Scene is itself a Hittable), destructors.
#pragma once

#include <vector>

#include "hittable.h"

class Scene : public Hittable {
public:
    Scene() {}
    ~Scene() override { clear(); }

    // A Scene owns its objects, so copying one would delete them twice. Forbid it.
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    void add(Hittable* object) { objects.push_back(object); }
    int size() const { return static_cast<int>(objects.size()); }

    void clear() {
        for (Hittable* object : objects)
            delete object;   // ~Hittable is virtual, so each object's own destructor runs
        objects.clear();
    }

    // The heart of polymorphism: one loop, every kind of shape.
    // obj->hit() runs Sphere::hit, Plane::hit or Triangle::hit depending on the real object.
    bool hit(const Ray& r, double tMin, double tMax, HitRecord& rec) const override {
        HitRecord temp;
        bool hitAnything = false;
        double closest = tMax;

        for (const Hittable* obj : objects) {
            if (obj->hit(r, tMin, closest, temp)) {
                hitAnything = true;
                closest = temp.t;      // only accept hits nearer than this from now on
                rec = temp;
            }
        }
        return hitAnything;
    }

private:
    std::vector<Hittable*> objects;
};
