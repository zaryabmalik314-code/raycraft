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
//   texture  <name> marble <r g b> <vein r g b> <scale>
//   texture  <name> brick  <r g b> <mortar r g b> <brickHeight>
//   texture  <name> image  <file.ppm>
//   material <name> textured <textureName>
//   box      <minX minY minZ> <maxX maxY maxZ> <material>
//   sphere   <x y z> <radius> <material>
//   plane    <px py pz> <nx ny nz> <material>
//   triangle <ax ay az> <bx by bz> <cx cy cz> <material>
//   cylinder <baseX baseY baseZ> <radius> <height> <material>
//   cone     <baseX baseY baseZ> <radius> <height> <material>
//   cube | pyramid | tetrahedron | gem | prism  <baseX baseY baseZ> <size> <turnDegrees> <material>
#pragma once

#include <fstream>
#include <map>
#include <sstream>
#include <string>

#include "camera.h"
#include "cylinder.h"
#include "material.h"
#include "mesh.h"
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
        textures.clear();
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
            } else if (cmd == "texture") {
                if (!readTexture(in, scene, lineNo)) return false;
            } else if (cmd == "box") {
                Point3 lo, hi; std::string m;
                if (!readVec(in, lo) || !readVec(in, hi) || !(in >> m)) return fail(lineNo, "box needs: min(x y z) max(x y z) material");
                const Material* mat = findMaterial(m, lineNo);
                if (!mat) return false;
                scene.add(Mesh::box(lo, hi, mat));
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
            } else if (cmd == "cylinder" || cmd == "cone") {
                Point3 b; double radius, height; std::string m;
                if (!readVec(in, b) || !(in >> radius >> height >> m)) return fail(lineNo, cmd + " needs: base(x y z) radius height material");
                const Material* mat = findMaterial(m, lineNo);
                if (!mat) return false;
                if (cmd == "cylinder") scene.add(new Cylinder(b, radius, height, mat));
                else scene.add(new Cone(b, radius, height, mat));
            } else if (cmd == "cube" || cmd == "pyramid" || cmd == "tetrahedron" || cmd == "gem" || cmd == "prism") {
                Point3 b; double size, turn; std::string m;
                if (!readVec(in, b) || !(in >> size >> turn >> m)) return fail(lineNo, cmd + " needs: base(x y z) size turnDegrees material");
                const Material* mat = findMaterial(m, lineNo);
                if (!mat) return false;
                if (cmd == "cube") scene.add(Mesh::cube(b, size, turn, mat));
                else if (cmd == "pyramid") scene.add(Mesh::pyramid(b, size, turn, mat));
                else if (cmd == "tetrahedron") scene.add(Mesh::tetrahedron(b, size, turn, mat));
                else if (cmd == "gem") scene.add(Mesh::gem(b, size, turn, mat));
                else scene.add(Mesh::prism(b, size, turn, mat));
            } else {
                return fail(lineNo, "unknown command '" + cmd + "'");
            }
        }
        return true;
    }

    const std::string& error() const { return errorMessage; }

private:
    std::map<std::string, const Material*> materials;   // name -> material, for this file only
    std::map<std::string, const Texture*> textures;     // name -> texture, for this file only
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
        } else if (type == "textured") {
            std::string t;
            if (!(in >> t)) return fail(lineNo, "textured needs: textureName");
            auto it = textures.find(t);
            if (it == textures.end()) return fail(lineNo, "texture '" + t + "' is not defined above this line");
            m = new Textured(it->second);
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

    bool readTexture(std::istringstream& in, Scene& scene, int lineNo) {
        std::string name, type;
        if (!(in >> name >> type)) return fail(lineNo, "texture needs: name type ...");
        Texture* t = nullptr;
        if (type == "marble" || type == "brick") {
            Colour a, b; double size;
            if (!readVec(in, a) || !readVec(in, b) || !(in >> size)) return fail(lineNo, type + " needs: r g b  r g b  size");
            if (type == "marble") t = new MarbleTexture(a, b, size);
            else t = new BrickTexture(a, b, size);
        } else if (type == "image") {
            std::string file;
            if (!(in >> file)) return fail(lineNo, "image needs: file.ppm");
            ImageTexture* img = new ImageTexture(file);
            if (!img->ok()) { delete img; return fail(lineNo, "cannot read picture '" + file + "' (needs a .ppm file, see tools/to_texture.ps1)"); }
            t = img;
        } else if (type == "solid") {
            Colour c;
            if (!readVec(in, c)) return fail(lineNo, "solid needs: r g b");
            t = new SolidColour(c);
        } else {
            return fail(lineNo, "unknown texture type '" + type + "'");
        }
        textures[name] = scene.addTexture(t);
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
