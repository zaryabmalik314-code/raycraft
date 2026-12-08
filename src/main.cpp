// RayCraft - Day 4: matte (Lambertian) materials, light that bounces, soft shadows.
#include <iostream>

#include "camera.h"
#include "material.h"
#include "plane.h"
#include "scene.h"
#include "sphere.h"
#include "triangle.h"

int main() {
    Scene world;

    const Material* ground = world.addMaterial(new Lambertian(Colour(0.55, 0.55, 0.55)));
    const Material* blue   = world.addMaterial(new Lambertian(Colour(0.1, 0.2, 0.5)));
    const Material* orange = world.addMaterial(new Lambertian(Colour(0.9, 0.42, 0.08)));
    const Material* green  = world.addMaterial(new Lambertian(Colour(0.2, 0.6, 0.3)));

    world.add(new Plane(Point3(0, -0.5, 0), Vec3(0, 1, 0), ground));
    world.add(new Sphere(Point3(0, 0, -1.2), 0.5, blue));
    world.add(new Sphere(Point3(-1.1, -0.1, -1.6), 0.4, orange));
    world.add(new Triangle(Point3(0.7, -0.5, -1.0), Point3(1.6, -0.5, -1.6), Point3(1.15, 0.5, -1.3), green));

    Camera cam;
    cam.imageWidth = 400;
    cam.samplesPerPixel = 100;
    cam.maxDepth = 50;
    cam.vfov = 60;
    cam.lookFrom = Point3(0, 0.4, 1);
    cam.lookAt = Point3(0, 0, -1.2);

    Image image = cam.render(world);

    if (!image.savePPM("renders/day4_diffuse.ppm") || !image.saveBMP("renders/day4_diffuse.bmp")) {
        std::cerr << "Could not write to the renders folder.\n";
        return 1;
    }
    std::cout << "Saved renders/day4_diffuse.bmp\n";
    return 0;
}
