// RayCraft - render a scene described in a text file, or generated from a sentence.
//
//   raycraft <scene file> <output name>
//   raycraft scenes/hero.txt renders/hero        ->  renders/hero.ppm and renders/hero.bmp
//
//   raycraft --prompt "<sentence>" <output name>
//   raycraft --prompt "3 glass balls on a checker floor at sunset" renders/gen
//       -> writes scenes/generated.txt, then renders it like any other scene file
#include <chrono>
#include <iostream>
#include <string>

#include "camera.h"
#include "scene.h"
#include "scene_generator.h"
#include "scene_loader.h"

int main(int argc, char* argv[]) {
    std::string scenePath = argc > 1 ? argv[1] : "scenes/three_spheres.txt";
    std::string outName = argc > 2 ? argv[2] : "renders/output";

    if (scenePath == "--prompt") {
        if (argc < 3) {
            std::cerr << "usage: raycraft --prompt \"<sentence>\" [output name]\n";
            return 1;
        }
        std::string prompt = argv[2];
        outName = argc > 3 ? argv[3] : "renders/generated";

        SceneGenerator generator;
        std::string sceneText = generator.generate(prompt);
        scenePath = "scenes/generated.txt";
        if (!generator.save("# Prompt: " + prompt + "\n" + sceneText, scenePath)) {
            std::cerr << "Could not write " << scenePath << '\n';
            return 1;
        }
        std::cout << "Understood: " << generator.summary() << '\n';
        if (!generator.ignoredWords().empty()) {
            std::cout << "Did not understand:";
            for (const std::string& w : generator.ignoredWords()) std::cout << ' ' << w;
            std::cout << '\n';
        }
        std::cout << "Scene written to " << scenePath << '\n';
    }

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
