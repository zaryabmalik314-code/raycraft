// RayCraft - Day 2: one sphere, shaded by its surface normal.
#include <iostream>

#include "hittable.h"
#include "image.h"
#include "ray.h"
#include "sphere.h"
#include "vec3.h"

// Colour seen along a ray.
Colour rayColour(const Ray& r, const Hittable& object) {
    HitRecord rec;
    if (object.hit(r, 0.0, 1e30, rec)) {
        // Map the normal (-1..1 per axis) to a colour (0..1 per channel).
        return 0.5 * (rec.normal + Colour(1, 1, 1));
    }
    Vec3 dir = unitVector(r.direction());
    double a = 0.5 * (dir.y() + 1.0);                        // -1..1  ->  0..1
    return (1.0 - a) * Colour(1.0, 1.0, 1.0) + a * Colour(0.5, 0.7, 1.0);   // white at the bottom, blue at the top
}

int main() {
    // ---- image ----
    const double aspectRatio = 16.0 / 9.0;
    const int width = 400;
    const int height = static_cast<int>(width / aspectRatio);
    Image image(width, height);

    // ---- scene: one sphere, used through a base-class pointer ----
    Hittable* object = new Sphere(Point3(0, 0, -1), 0.5);

    // ---- camera ----
    const double focalLength = 1.0;
    const double viewportHeight = 2.0;
    const double viewportWidth = viewportHeight * (double(width) / height);
    const Point3 cameraCentre(0, 0, 0);

    const Vec3 viewportU(viewportWidth, 0, 0);      // across the screen
    const Vec3 viewportV(0, -viewportHeight, 0);    // down the screen
    const Vec3 pixelDeltaU = viewportU / width;
    const Vec3 pixelDeltaV = viewportV / height;

    const Point3 viewportTopLeft = cameraCentre - Vec3(0, 0, focalLength) - viewportU / 2 - viewportV / 2;
    const Point3 firstPixel = viewportTopLeft + 0.5 * (pixelDeltaU + pixelDeltaV);

    // ---- render ----
    for (int y = 0; y < height; y++) {
        std::clog << "\rRows remaining: " << (height - y) << ' ' << std::flush;
        for (int x = 0; x < width; x++) {
            Point3 pixelCentre = firstPixel + (x * pixelDeltaU) + (y * pixelDeltaV);
            Ray r(cameraCentre, pixelCentre - cameraCentre);
            image.setPixel(x, y, rayColour(r, *object));
        }
    }
    std::clog << "\rDone.                 \n";

    delete object;   // runs ~Sphere then ~Hittable, because ~Hittable is virtual

    // ---- save ----
    bool ok = image.savePPM("renders/day2_sphere.ppm") && image.saveBMP("renders/day2_sphere.bmp");
    if (!ok) {
        std::cerr << "Could not write to the renders folder.\n";
        return 1;
    }
    std::cout << "Saved renders/day2_sphere.ppm and renders/day2_sphere.bmp\n";
    std::cout << "Sample Vec3 print (friend operator<<): " << Vec3(1, 2, 3) << '\n';
    return 0;
}
