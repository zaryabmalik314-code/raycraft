// material.h - how a surface reacts when a ray hits it.
// OOP topics: second abstract class, pure virtual function, run-time polymorphism.
#pragma once

#include <cmath>

#include "hittable.h"
#include "texture.h"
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

    // Light given off by the surface. Normal virtual (not pure) with a default of "no light":
    // only Light overrides it, every other material keeps the default.
    virtual Colour emitted() const { return Colour(0, 0, 0); }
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

// Mirror-like surface: reflection r = d - 2(d.n)n, blurred by "fuzz" (0 = perfect mirror).
class Metal : public Material {
public:
    Metal(const Colour& albedo, double fuzz) : albedo(albedo), fuzz(fuzz < 1 ? fuzz : 1) {}

    bool scatter(const Ray& in, const HitRecord& rec, Colour& attenuation, Ray& scattered) const override {
        Vec3 reflected = reflect(in.direction(), rec.normal);
        reflected = unitVector(reflected) + (fuzz * randomUnitVector());
        scattered = Ray(rec.p, reflected);
        attenuation = albedo;
        return dot(scattered.direction(), rec.normal) > 0;   // fuzz pushed it under the surface: absorb
    }

private:
    Colour albedo;
    double fuzz;
};

// Glass / water: the ray bends (Snell's law) or reflects, depending on the angle.
class Dielectric : public Material {
public:
    Dielectric(double refractionIndex) : refractionIndex(refractionIndex) {}

    bool scatter(const Ray& in, const HitRecord& rec, Colour& attenuation, Ray& scattered) const override {
        attenuation = Colour(1.0, 1.0, 1.0);   // clear glass absorbs nothing
        double ri = rec.frontFace ? (1.0 / refractionIndex) : refractionIndex;

        Vec3 unitDirection = unitVector(in.direction());
        double cosTheta = std::fmin(dot(-unitDirection, rec.normal), 1.0);
        double sinTheta = std::sqrt(1.0 - cosTheta * cosTheta);

        // Snell: n1 sin(t1) = n2 sin(t2). If sin(t2) would exceed 1, the ray cannot leave: total internal reflection.
        bool cannotRefract = ri * sinTheta > 1.0;
        Vec3 direction;
        if (cannotRefract || reflectance(cosTheta, ri) > randomDouble())
            direction = reflect(unitDirection, rec.normal);
        else
            direction = refract(unitDirection, rec.normal, ri);

        scattered = Ray(rec.p, direction);
        return true;
    }

private:
    double refractionIndex;

    // Schlick's approximation: glass reflects more when you look at it from a steep angle.
    static double reflectance(double cosine, double ri) {
        double r0 = (1 - ri) / (1 + ri);
        r0 = r0 * r0;
        return r0 + (1 - r0) * std::pow(1 - cosine, 5);
    }
};

// Checkerboard floor: a matte surface whose colour alternates in 3D squares of size "scale".
// Added after the renderer was finished - it needed no change anywhere except the scene loader.
class Checker : public Material {
public:
    Checker(const Colour& even, const Colour& odd, double scale) : even(even), odd(odd), scale(scale) {}

    bool scatter(const Ray&, const HitRecord& rec, Colour& attenuation, Ray& scattered) const override {
        int ix = static_cast<int>(std::floor(rec.p.x() / scale));
        int iy = static_cast<int>(std::floor(rec.p.y() / scale + 1e-6));
        int iz = static_cast<int>(std::floor(rec.p.z() / scale));
        attenuation = ((ix + iy + iz) % 2 == 0) ? even : odd;

        Vec3 direction = rec.normal + randomUnitVector();
        if (direction.nearZero()) direction = rec.normal;
        scattered = Ray(rec.p, direction);
        return true;
    }

private:
    Colour even, odd;
    double scale;
};

// Matte surface whose colour comes from a Texture (marble, bricks, a picture, ...).
// Composition: the material HAS a texture; it does not know which kind.
class Textured : public Material {
public:
    Textured(const Texture* texture) : texture(texture) {}

    bool scatter(const Ray&, const HitRecord& rec, Colour& attenuation, Ray& scattered) const override {
        Vec3 direction = rec.normal + randomUnitVector();
        if (direction.nearZero()) direction = rec.normal;
        scattered = Ray(rec.p, direction);
        attenuation = texture->value(rec.u, rec.v, rec.p);
        return true;
    }

private:
    const Texture* texture;
};

// Glowing surface: gives off light and does not bounce rays. Overrides emitted() as well as scatter().
class Light : public Material {
public:
    Light(const Colour& colour, double strength) : glow(colour * strength) {}

    bool scatter(const Ray&, const HitRecord&, Colour&, Ray&) const override { return false; }
    Colour emitted() const override { return glow; }

private:
    Colour glow;
};
