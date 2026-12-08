// RayCraft - Day 5: metal and glass. Three materials, one virtual function.
#include <iostream>

#include "camera.h"
#include "material.h"
#include "plane.h"
#include "scene.h"
#include "sphere.h"

int main() {
    Scene world;

    const Material* ground = world.addMaterial(new Lambertian(Colour(0.8, 0.8, 0.0)));
    const Material* matte  = world.addMaterial(new Lambertian(Colour(0.1, 0.2, 0.5)));
    const Material* glass  = world.addMaterial(new Dielectric(1.5));
    const Material* bubble = world.addMaterial(new Dielectric(1.0 / 1.5));   // air inside glass: a hollow sphere
    const Material* gold   = world.addMaterial(new Metal(Colour(0.8, 0.6, 0.2), 0.15));

    world.add(new Sphere(Point3(0, -100.5, -1), 100, ground));
    world.add(new Sphere(Point3(0, 0, -1.2), 0.5, matte));
    world.add(new Sphere(Point3(-1, 0, -1), 0.5, glass));
    world.add(new Sphere(Point3(-1, 0, -1), 0.4, bubble));
    world.add(new Sphere(Point3(1, 0, -1), 0.5, gold));

    Camera cam;
    cam.imageWidth = 600;
    cam.samplesPerPixel = 200;
    cam.maxDepth = 50;
    cam.vfov = 45;
    cam.lookFrom = Point3(-2, 1.4, 1.5);
    cam.lookAt = Point3(0, 0, -1);
    cam.defocusAngle = 1.2;
    cam.focusDistance = 3.0;

    Image image = cam.render(world);

    if (!image.savePPM("renders/day5_materials.ppm") || !image.saveBMP("renders/day5_materials.bmp")) {
        std::cerr << "Could not write to the renders folder.\n";
        return 1;
    }
    std::cout << "Saved renders/day5_materials.bmp\n";
    return 0;
}
