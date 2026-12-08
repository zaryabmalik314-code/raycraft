// RayCraft - Day 3: many objects in one Scene, a movable camera, smooth edges.
#include <iostream>

#include "camera.h"
#include "plane.h"
#include "scene.h"
#include "sphere.h"
#include "triangle.h"

int main() {
    // One list, three different kinds of shape - all stored as Hittable*.
    Scene world;
    world.add(new Plane(Point3(0, -0.5, 0), Vec3(0, 1, 0)));
    world.add(new Sphere(Point3(0, 0, -1.2), 0.5));
    world.add(new Sphere(Point3(-1.1, -0.1, -1.6), 0.4));
    world.add(new Triangle(Point3(0.7, -0.5, -1.0), Point3(1.6, -0.5, -1.6), Point3(1.15, 0.5, -1.3)));

    Camera cam;
    cam.imageWidth = 400;
    cam.samplesPerPixel = 50;
    cam.vfov = 60;
    cam.lookFrom = Point3(0, 0.4, 1);
    cam.lookAt = Point3(0, 0, -1.2);

    Image image = cam.render(world);

    if (!image.savePPM("renders/day3_scene.ppm") || !image.saveBMP("renders/day3_scene.bmp")) {
        std::cerr << "Could not write to the renders folder.\n";
        return 1;
    }
    std::cout << "Scene has " << world.size() << " objects. Saved renders/day3_scene.bmp\n";
    return 0;
}
