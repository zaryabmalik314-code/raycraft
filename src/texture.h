// texture.h - what colour a surface has at each point.
// OOP topics: a third abstract class (Texture), four derived classes, file handling (ImageTexture
// reads a PPM picture with ifstream in binary mode), composition (MarbleTexture HAS a Perlin).
//
// A Material decides HOW light bounces; a Texture decides WHAT COLOUR it is at that spot.
// Keeping them separate means any texture works with the Textured material, and new textures
// need no change to materials, shapes or the camera.
#pragma once

#include <algorithm>
#include <cmath>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#include "vec3.h"

class Texture {
public:
    virtual ~Texture() {}

    // u, v: position on the surface (0..1), set by the shape that was hit.
    // p: the hit point in the world, for "solid" textures like marble that fill space.
    virtual Colour value(double u, double v, const Point3& p) const = 0;
};

// One flat colour everywhere.
class SolidColour : public Texture {
public:
    SolidColour(const Colour& c) : colour(c) {}
    Colour value(double, double, const Point3&) const override { return colour; }

private:
    Colour colour;
};

// Perlin noise: smooth random values in 3D, the standard way to fake natural patterns.
class Perlin {
public:
    Perlin() {
        std::mt19937 rng(1947);   // fixed seed: the same marble every run
        std::uniform_real_distribution<double> d(-1.0, 1.0);
        for (int i = 0; i < count; i++) gradients[i] = unitVector(Vec3(d(rng), d(rng), d(rng)));
        for (int axis = 0; axis < 3; axis++) {
            for (int i = 0; i < count; i++) perm[axis][i] = i;
            std::shuffle(perm[axis], perm[axis] + count, rng);
        }
    }

    // Smooth noise in about -1..1.
    double noise(const Point3& p) const {
        double fx = std::floor(p.x()), fy = std::floor(p.y()), fz = std::floor(p.z());
        double u = p.x() - fx, v = p.y() - fy, w = p.z() - fz;
        int i = static_cast<int>(fx), j = static_cast<int>(fy), k = static_cast<int>(fz);

        double uu = u * u * (3 - 2 * u), vv = v * v * (3 - 2 * v), ww = w * w * (3 - 2 * w);
        double sum = 0;
        for (int a = 0; a < 2; a++)
            for (int b = 0; b < 2; b++)
                for (int c = 0; c < 2; c++) {
                    const Vec3& g = gradients[perm[0][(i + a) & 255] ^ perm[1][(j + b) & 255] ^ perm[2][(k + c) & 255]];
                    Vec3 offset(u - a, v - b, w - c);
                    sum += (a * uu + (1 - a) * (1 - uu)) * (b * vv + (1 - b) * (1 - vv)) *
                           (c * ww + (1 - c) * (1 - ww)) * dot(g, offset);
                }
        return sum;
    }

    // Several layers of noise added together: gives veins and swirls.
    double turbulence(Point3 p, int depth = 7) const {
        double sum = 0, weight = 1.0;
        for (int i = 0; i < depth; i++) {
            sum += weight * noise(p);
            weight *= 0.5;
            p *= 2;
        }
        return std::fabs(sum);
    }

private:
    static const int count = 256;
    Vec3 gradients[count];
    int perm[3][count];
};

// White marble with grey veins (or any two colours), made from Perlin turbulence.
class MarbleTexture : public Texture {
public:
    MarbleTexture(const Colour& base, const Colour& vein, double scale) : base(base), vein(vein), scale(scale) {}

    Colour value(double, double, const Point3& p) const override {
        double t = 0.5 * (1 + std::sin(scale * p.z() + scale * p.x() * 0.5 + 8 * noise.turbulence(p * scale * 0.6)));
        t = std::pow(t, 3);   // thin dark veins, mostly base colour
        return (1 - t) * base + t * vein;
    }

private:
    Colour base, vein;
    double scale;
    Perlin noise;
};

// Bricks in rows, every other row shifted by half a brick, with mortar lines between.
// Uses the world position, so it works on walls facing x or z without any u,v.
class BrickTexture : public Texture {
public:
    BrickTexture(const Colour& brick, const Colour& mortar, double brickHeight)
        : brick(brick), mortar(mortar), h(brickHeight) {}

    Colour value(double, double, const Point3& p) const override {
        double row = std::floor(p.y() / h);
        double along = (p.x() + p.z()) / (h * 2.2) + (static_cast<long long>(row) % 2 ? 0.5 : 0.0);
        double fy = p.y() / h - row;
        double fx = along - std::floor(along);
        double gap = 0.07;
        if (fy < gap || fx < gap * 0.5) return mortar;
        // small colour change per brick so the wall does not look flat
        double shade = 0.85 + 0.15 * std::fmod(std::fabs(std::sin(row * 12.9898 + std::floor(along) * 78.233) * 43758.5453), 1.0);
        return brick * shade;
    }

private:
    Colour brick, mortar;
    double h;
};

// A picture loaded from a PPM file (P6 binary or P3 text) and wrapped around the shape with u, v.
// tools/to_texture.ps1 turns a .png or .jpg into .ppm with ffmpeg.
class ImageTexture : public Texture {
public:
    explicit ImageTexture(const std::string& path) { loaded = load(path); }

    bool ok() const { return loaded; }

    Colour value(double u, double v, const Point3&) const override {
        if (!loaded) return Colour(1, 0, 1);   // bright pink shows a missing picture
        u = u - std::floor(u);
        v = 1.0 - (v - std::floor(v));          // pictures are stored top row first
        int x = std::min(static_cast<int>(u * width), width - 1);
        int y = std::min(static_cast<int>(v * height), height - 1);
        return pixels[static_cast<std::size_t>(y) * width + x];
    }

private:
    int width = 0, height = 0;
    std::vector<Colour> pixels;
    bool loaded = false;

    static void skipComments(std::istream& in) {
        in >> std::ws;
        while (in.peek() == '#') {
            std::string line;
            std::getline(in, line);
            in >> std::ws;
        }
    }

    bool load(const std::string& path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) return false;
        std::string magic;
        int maxValue;
        in >> magic;
        if (magic != "P6" && magic != "P3") return false;
        skipComments(in); in >> width;
        skipComments(in); in >> height;
        skipComments(in); in >> maxValue;
        if (!in || width <= 0 || height <= 0 || maxValue <= 0 || maxValue > 255) return false;
        in.get();   // the single whitespace after the header

        pixels.resize(static_cast<std::size_t>(width) * height);
        for (Colour& c : pixels) {
            int rgb[3];
            for (int& channel : rgb) {
                if (magic == "P6") channel = in.get();
                else in >> channel;
            }
            if (!in) return false;
            // pictures are stored with gamma; square to get back to linear light (the output takes the square root)
            double r = rgb[0] / double(maxValue), g = rgb[1] / double(maxValue), b = rgb[2] / double(maxValue);
            c = Colour(r * r, g * g, b * b);
        }
        return true;
    }
};
