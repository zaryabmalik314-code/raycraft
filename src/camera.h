// camera.h - builds rays for every pixel and renders a scene into an Image.
// OOP topics: encapsulation (settings public, internals private), composition.
#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

#include "hittable.h"
#include "image.h"
#include "material.h"
#include "ray.h"
#include "utils.h"
#include "vec3.h"

class Camera {
public:
    // ---- settings (change these before calling render) ----
    double aspectRatio = 16.0 / 9.0;
    int imageWidth = 400;
    int samplesPerPixel = 10;        // rays per pixel: more = smoother edges, slower
    int maxDepth = 10;               // how many times a ray may bounce
    double vfov = 90;                // vertical field of view in degrees
    Point3 lookFrom = Point3(0, 0, 0);
    Point3 lookAt = Point3(0, 0, -1);
    Vec3 vup = Vec3(0, 1, 0);        // which way is "up" for the camera
    double defocusAngle = 0;         // lens blur: 0 = everything sharp
    double focusDistance = 0;        // distance that is perfectly sharp (0 = the lookAt point)
    Colour skyTop = Colour(0.5, 0.7, 1.0);     // sky colour straight up
    Colour skyBottom = Colour(1.0, 1.0, 1.0);  // sky colour at the horizon

    Image render(const Hittable& world) {
        initialise();
        Image image(imageWidth, imageHeight);

        // Split the rows between all CPU cores.
        std::atomic<int> nextRow(0), rowsDone(0);
        std::mutex printLock;
        auto worker = [&]() {
            int y;
            while ((y = nextRow++) < imageHeight) {
                for (int x = 0; x < imageWidth; x++) {
                    Colour sum(0, 0, 0);
                    for (int s = 0; s < samplesPerPixel; s++)
                        sum += rayColour(getRay(x, y), maxDepth, world);
                    image.setPixel(x, y, sum / samplesPerPixel);
                }
                int done = ++rowsDone;
                if (done % 10 == 0 || done == imageHeight) {
                    std::lock_guard<std::mutex> lock(printLock);
                    std::clog << "\rRendering: " << (100 * done / imageHeight) << "%   " << std::flush;
                }
            }
        };

        unsigned threads = std::max(1u, std::thread::hardware_concurrency());
        std::vector<std::thread> pool;
        for (unsigned i = 0; i < threads; i++) pool.emplace_back(worker);
        for (std::thread& t : pool) t.join();
        std::clog << "\rRendering: done on " << threads << " threads.\n";
        return image;
    }

private:
    int imageHeight = 0;
    Point3 centre;
    Point3 pixel00;           // centre of the top-left pixel
    Vec3 pixelDeltaU;         // step to the next pixel right
    Vec3 pixelDeltaV;         // step to the next pixel down
    Vec3 defocusDiskU;        // lens radius along the camera's right axis
    Vec3 defocusDiskV;        // lens radius along the camera's up axis

    void initialise() {
        imageHeight = std::max(1, static_cast<int>(imageWidth / aspectRatio));
        centre = lookFrom;

        double focalLength = focusDistance > 0 ? focusDistance : (lookFrom - lookAt).length();
        double h = std::tan(degreesToRadians(vfov) / 2);
        double viewportHeight = 2 * h * focalLength;
        double viewportWidth = viewportHeight * (double(imageWidth) / imageHeight);

        // Camera's own axes: w points backwards, u right, v up.
        Vec3 w = unitVector(lookFrom - lookAt);
        Vec3 u = unitVector(cross(vup, w));
        Vec3 v = cross(w, u);

        Vec3 viewportU = viewportWidth * u;
        Vec3 viewportV = viewportHeight * -v;
        pixelDeltaU = viewportU / imageWidth;
        pixelDeltaV = viewportV / imageHeight;

        Point3 upperLeft = centre - focalLength * w - viewportU / 2 - viewportV / 2;
        pixel00 = upperLeft + 0.5 * (pixelDeltaU + pixelDeltaV);

        double defocusRadius = focalLength * std::tan(degreesToRadians(defocusAngle / 2));
        defocusDiskU = u * defocusRadius;
        defocusDiskV = v * defocusRadius;
    }

    // A ray through a random point inside pixel (x, y). Averaging many of these smooths the edges.
    Ray getRay(int x, int y) const {
        double ox = randomDouble() - 0.5;
        double oy = randomDouble() - 0.5;
        Point3 sample = pixel00 + ((x + ox) * pixelDeltaU) + ((y + oy) * pixelDeltaV);

        // With lens blur on, rays start from a random point on a small disk instead of one point.
        Point3 origin = centre;
        if (defocusAngle > 0) {
            Vec3 p = randomInUnitDisk();
            origin = centre + (p.x() * defocusDiskU) + (p.y() * defocusDiskV);
        }
        return Ray(origin, sample - origin);
    }

    // Follow a ray through the scene. Each bounce asks the hit surface's Material what happens
    // next - Lambertian, Metal and Dielectric all answer through the same virtual function.
    Colour rayColour(const Ray& r, int depth, const Hittable& world) const {
        if (depth <= 0) return Colour(0, 0, 0);   // bounced too many times: no light left

        HitRecord rec;
        if (world.hit(r, 0.001, INF, rec)) {      // 0.001 stops a ray re-hitting the point it left from
            if (!rec.mat) return Colour(0, 0, 0);
            Ray scattered;
            Colour attenuation;
            Colour glow = rec.mat->emitted();     // black for everything except Light
            if (rec.mat->scatter(r, rec, attenuation, scattered))
                return glow + attenuation * rayColour(scattered, depth - 1, world);
            return glow;
        }

        Vec3 dir = unitVector(r.direction());
        double a = 0.5 * (dir.y() + 1.0);
        return (1.0 - a) * skyBottom + a * skyTop;
    }
};
