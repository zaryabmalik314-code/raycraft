// RayCraft - render a scene described in a text file.
//
//   raycraft <scene file> <output name>
//   raycraft scenes/hero.txt renders/hero      ->  renders/hero.ppm and renders/hero.bmp
#include <chrono>
#include <iostream>
#include <string>

#include "camera.h"
#include "scene.h"
#include "scene_loader.h"

int main(int argc, char* argv[]) {
    std::string scenePath = argc > 1 ? argv[1] : "scenes/three_spheres.txt";
    std::string outName = argc > 2 ? argv[2] : "renders/output";

    Scene world;
    Camera cam;
    SceneLoader loader;

    if (!loader.load(scenePath, world, cam)) {
        std::cerr << scenePath << ": " << loader.error() << '\n';
        return 1;
    }
    std::cout << "Loaded " << scenePath << " (" << world.size() << " objects), "
              << cam.imageWidth << " px wide, " << cam.samplesPerPixel << " samples per pixel\n";

    auto start = std::chrono::steady_clock::now();
    Image image = cam.render(world);
    double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    if (!image.savePPM(outName + ".ppm") || !image.saveBMP(outName + ".bmp")) {
        std::cerr << "Could not write " << outName << ".ppm / .bmp\n";
        return 1;
    }
    std::cout << "Rendered in " << seconds << " s. Saved " << outName << ".ppm and " << outName << ".bmp\n";
    return 0;
}
