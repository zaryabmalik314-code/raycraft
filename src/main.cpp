// RayCraft - render a scene described in a text file, or generated from a sentence.
//
//   raycraft <scene file> <output name>
//   raycraft scenes/hero.txt renders/hero        ->  renders/hero.ppm and renders/hero.bmp
//
//   raycraft --prompt "<sentence>" <output name>
//   raycraft --prompt "3 glass balls on a checker floor at sunset" renders/gen
//       -> writes scenes/generated.txt, then renders it like any other scene file
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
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

    // Animation: raycraft <scene> <name> --orbit <frames> [degrees] [samples] [width]
    // The camera circles the point it looks at; each frame is saved as <name>_000.bmp, <name>_001.bmp, ...
    if (argc > 4 && std::string(argv[3]) == "--orbit") {
        int frames = std::max(1, std::atoi(argv[4]));
        double degrees = argc > 5 ? std::atof(argv[5]) : 360.0;
        if (argc > 6) cam.samplesPerPixel = std::max(1, std::atoi(argv[6]));
        if (argc > 7) cam.imageWidth = std::max(16, std::atoi(argv[7]));
        Vec3 offset = cam.lookFrom - cam.lookAt;
        auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < frames; i++) {
            double a = degreesToRadians(degrees * i / frames);
            double c = std::cos(a), s = std::sin(a);
            cam.lookFrom = cam.lookAt + Vec3(offset.x() * c - offset.z() * s, offset.y(), offset.x() * s + offset.z() * c);
            Image image = cam.render(world);
            char file[512];
            std::snprintf(file, sizeof file, "%s_%03d.bmp", outName.c_str(), i);
            if (!image.saveBMP(file)) {
                std::cerr << "Could not write " << file << '\n';
                return 1;
            }
            double spent = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            std::cout << "Frame " << (i + 1) << " of " << frames << " done, about "
                      << static_cast<int>(spent / (i + 1) * (frames - i - 1)) << " s left\n" << std::flush;
        }
        return 0;
    }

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
