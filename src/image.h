// image.h - stores pixels in memory and saves them to disk.
// OOP topics: encapsulation, file handling (ofstream, text mode and binary mode).
#pragma once

#include <cmath>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

#include "vec3.h"

class Image {
public:
    Image(int width, int height) : w(width), h(height), pixels(width * height) {}

    int width() const { return w; }
    int height() const { return h; }

    void setPixel(int x, int y, const Colour& c) { pixels[y * w + x] = c; }
    const Colour& getPixel(int x, int y) const { return pixels[y * w + x]; }

    // PPM: plain-text image format. Easy to read, but Windows cannot open it directly.
    bool savePPM(const std::string& path) const {
        std::ofstream out(path);
        if (!out) return false;
        out << "P3\n" << w << ' ' << h << "\n255\n";
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                const Colour& c = getPixel(x, y);
                out << toByte(c.x()) << ' ' << toByte(c.y()) << ' ' << toByte(c.z()) << '\n';
            }
        return true;
    }

    // BMP: binary format that opens in Windows Photos.
    bool saveBMP(const std::string& path) const {
        std::ofstream out(path, std::ios::binary);
        if (!out) return false;

        const int rowSize = (3 * w + 3) & ~3;   // each row is padded to a multiple of 4 bytes
        const uint32_t dataSize = rowSize * h;
        const uint32_t fileSize = 54 + dataSize;

        unsigned char header[54] = {'B', 'M'};
        put32(header + 2, fileSize);
        put32(header + 10, 54);        // where the pixel data starts
        put32(header + 14, 40);        // size of the info header
        put32(header + 18, w);
        put32(header + 22, h);
        header[26] = 1;                // colour planes
        header[28] = 24;               // bits per pixel
        put32(header + 34, dataSize);
        out.write(reinterpret_cast<const char*>(header), 54);

        std::vector<unsigned char> row(rowSize, 0);
        for (int y = h - 1; y >= 0; y--) {        // BMP stores the bottom row first
            for (int x = 0; x < w; x++) {
                const Colour& c = getPixel(x, y);
                row[3 * x + 0] = static_cast<unsigned char>(toByte(c.z()));   // BMP order is blue, green, red
                row[3 * x + 1] = static_cast<unsigned char>(toByte(c.y()));
                row[3 * x + 2] = static_cast<unsigned char>(toByte(c.x()));
            }
            out.write(reinterpret_cast<const char*>(row.data()), rowSize);
        }
        return true;
    }

private:
    int w, h;
    std::vector<Colour> pixels;

    // colour component in [0,1] -> byte in [0,255]
    static int toByte(double v) {
        v = (v > 0.0) ? std::sqrt(v) : 0.0;   // gamma 2: screens expect brightness on a curve, not a straight line
        if (v < 0.0) v = 0.0;
        if (v > 0.999) v = 0.999;
        return static_cast<int>(256 * v);
    }

    static void put32(unsigned char* p, uint32_t v) {
        p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; p[2] = (v >> 16) & 0xFF; p[3] = (v >> 24) & 0xFF;
    }
};
