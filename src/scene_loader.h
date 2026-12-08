// scene_loader.h - reads a scene description from a text file.
// OOP topics: file handling (ifstream), encapsulation, building objects through base-class pointers.
//
// File format (one command per line, # starts a comment):
//   image    <width> <aspectW> <aspectH>
//   quality  <samplesPerPixel> <maxBounces>
//   camera   <fromX fromY fromZ>  <atX atY atZ>  <fieldOfView>
//   lens     <blurAngle> <focusDistance>
//   sky      <top r g b> <horizon r g b>
//   material <name> lambertian <r g b>
//   material <name> metal      <r g b> <fuzz>
//   material <name> dielectric <refractionIndex>
//   material <name> checker    <r g b> <r g b> <squareSize>
//   material <name> light      <r g b> <strength>
//   sphere   <x y z> <radius> <material>
//   plane    <px py pz> <nx ny nz> <material>
//   triangle <ax ay az> <bx by bz> <cx cy cz> <material>
#pragma once

#include <fstream>
#include <map>
#include <sstream>
#include <string>

#include "camera.h"
#include "material.h"
#include "plane.h"
#include "scene.h"
#include "sphere.h"
#include "triangle.h"

class SceneLoader {
public:
    bool load(const std::string& path, Scene& scene, Camera& camera) {
        std::ifstream file(path);
        if (!file.is_open()) return fail(0, "cannot open file '" + path + "'");

        materials.clear();
        std::string line;
        int lineNo = 0;

        while (std::getline(file, line)) {      // loop on the read itself, not on eof()
            lineNo++;
            std::size_t hash = line.find('#');
            if (hash != std::string::npos) line = line.substr(0, hash);

            std::istringstream in(line);
            std::string cmd;
            if (!(in >> cmd)) continue;          // blank line

            if (cmd == "image") {
                double aw, ah;
                if (!(in >> camera.imageWidth >> aw >> ah)) return fail(lineNo, "image needs: width aspectW aspectH");
                camera.aspectRatio = aw / ah;
            } else if (cmd == "quality") {
                if (!(in >> camera.samplesPerPixel >> camera.maxDepth)) return fail(lineNo, "quality needs: samples bounces");
            } else if (cmd == "camera") {
                if (!readVec(in, camera.lookFrom) || !readVec(in, camera.lookAt) || !(in >> camera.vfov))
                    return fail(lineNo, "camera needs: from(x y z) at(x y z) fov");
            } else if (cmd == "lens") {
                if (!(in >> camera.defocusAngle >> camera.focusDistance)) return fail(lineNo, "lens needs: blurAngle focusDistance");
            } else if (cmd == "sky") {
                if (!readVec(in, camera.skyTop) || !readVec(in, camera.skyBottom)) return fail(lineNo, "sky needs: top(r g b) horizon(r g b)");
            } else if (cmd == "material") {
                if (!readMaterial(in, scene, lineNo)) return false;
            } else if (cmd == "sphere") {
                Point3 c; double r; std::string m;
                if (!readVec(in, c) || !(in >> r >> m)) return fail(lineNo, "sphere needs: x y z radius material");
                const Material* mat = findMaterial(m, lineNo);
                if (!mat) return false;
                scene.add(new Sphere(c, r, mat));
            } else if (cmd == "plane") {
                Point3 p; Vec3 n; std::string m;
                if (!readVec(in, p) || !readVec(in, n) || !(in >> m)) return fail(lineNo, "plane needs: point(x y z) normal(x y z) material");
                const Material* mat = findMaterial(m, lineNo);
                if (!mat) return false;
                scene.add(new Plane(p, n, mat));
            } else if (cmd == "triangle") {
                Point3 a, b, c; std::string m;
                if (!readVec(in, a) || !readVec(in, b) || !readVec(in, c) || !(in >> m))
                    return fail(lineNo, "triangle needs: three corners (x y z each) and a material");
                const Material* mat = findMaterial(m, lineNo);
                if (!mat) return false;
                scene.add(new Triangle(a, b, c, mat));
            } else {
                return fail(lineNo, "unknown command '" + cmd + "'");
            }
        }
        return true;
    }

    const std::string& error() const { return errorMessage; }

private:
    std::map<std::string, const Material*> materials;   // name -> material, for this file only
    std::string errorMessage;

    bool fail(int lineNo, const std::string& msg) {
        errorMessage = (lineNo > 0 ? "line " + std::to_string(lineNo) + ": " : std::string()) + msg;
        return false;
    }

    static bool readVec(std::istringstream& in, Vec3& v) {
        double x, y, z;
        if (!(in >> x >> y >> z)) return false;
        v = Vec3(x, y, z);
        return true;
    }

    bool readMaterial(std::istringstream& in, Scene& scene, int lineNo) {
        std::string name, type;
        if (!(in >> name >> type)) return fail(lineNo, "material needs: name type ...");

        Material* m = nullptr;
        if (type == "lambertian") {
            Colour c;
            if (!readVec(in, c)) return fail(lineNo, "lambertian needs: r g b");
            m = new Lambertian(c);
        } else if (type == "metal") {
            Colour c; double fuzz;
            if (!readVec(in, c) || !(in >> fuzz)) return fail(lineNo, "metal needs: r g b fuzz");
            m = new Metal(c, fuzz);
        } else if (type == "dielectric") {
            double ri;
            if (!(in >> ri)) return fail(lineNo, "dielectric needs: refractionIndex");
            m = new Dielectric(ri);
        } else if (type == "checker") {
            Colour a, b; double size;
            if (!readVec(in, a) || !readVec(in, b) || !(in >> size)) return fail(lineNo, "checker needs: r g b  r g b  squareSize");
            m = new Checker(a, b, size);
        } else if (type == "light") {
            Colour c; double strength;
            if (!readVec(in, c) || !(in >> strength)) return fail(lineNo, "light needs: r g b strength");
            m = new Light(c, strength);
        } else {
            return fail(lineNo, "unknown material type '" + type + "'");
        }
        materials[name] = scene.addMaterial(m);
        return true;
    }

    const Material* findMaterial(const std::string& name, int lineNo) {
        auto it = materials.find(name);
        if (it == materials.end()) {
            fail(lineNo, "material '" + name + "' is not defined above this line");
            return nullptr;
        }
        return it->second;
    }
};
