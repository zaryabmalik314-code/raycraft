// RayCraft - Day 1: send one ray through every pixel and colour it by direction (a sky gradient).
#include <iostream>

#include "image.h"
#include "ray.h"
#include "vec3.h"

// Colour seen along a ray. Day 1: nothing in the scene yet, so every ray sees the sky.
Colour rayColour(const Ray& r) {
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
            image.setPixel(x, y, rayColour(r));
        }
    }
    std::clog << "\rDone.                 \n";

    // ---- save ----
    bool ok = image.savePPM("renders/day1_gradient.ppm") && image.saveBMP("renders/day1_gradient.bmp");
    if (!ok) {
        std::cerr << "Could not write to the renders folder.\n";
        return 1;
    }
    std::cout << "Saved renders/day1_gradient.ppm and renders/day1_gradient.bmp\n";
    std::cout << "Sample Vec3 print (friend operator<<): " << Vec3(1, 2, 3) << '\n';
    return 0;
}
