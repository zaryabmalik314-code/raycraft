// material.h - how a surface reacts when a ray hits it.
// OOP topics: second abstract class, pure virtual function, run-time polymorphism.
#pragma once

#include <cmath>

#include "hittable.h"
#include "ray.h"
#include "utils.h"
#include "vec3.h"

class Material {
public:
    virtual ~Material() {}

    // Given the incoming ray and the hit point, decide:
    //   attenuation - how much of each colour survives the bounce
    //   scattered   - the new ray leaving the surface
    // Returns false if the ray is absorbed.
    virtual bool scatter(const Ray& in, const HitRecord& rec, Colour& attenuation, Ray& scattered) const = 0;
};

// Matte surface: light bounces off in a random direction (Lambert's cosine law).
class Lambertian : public Material {
public:
    Lambertian(const Colour& albedo) : albedo(albedo) {}

    bool scatter(const Ray&, const HitRecord& rec, Colour& attenuation, Ray& scattered) const override {
        Vec3 direction = rec.normal + randomUnitVector();
        if (direction.nearZero()) direction = rec.normal;   // random vector cancelled the normal out
        scattered = Ray(rec.p, direction);
        attenuation = albedo;
        return true;
    }

private:
    Colour albedo;
};
