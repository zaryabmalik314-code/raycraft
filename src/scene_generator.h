// scene_generator.h - turns a plain English sentence into a RayCraft scene file.
//
//   "3 glass balls and 1 gold ball on a checker floor at sunset"
//
// The generator reads the words one by one. Numbers, sizes, colours and materials are collected
// until a noun like "ball" or "spheres" closes the group. Words after "on" describe the floor.
// Sky words (sunset, night, space) change the sky and lighting. The result is written as an
// ordinary scene file, which SceneLoader then reads, so the renderer itself is unchanged.
//
// OOP topics: encapsulation (all parsing state is private), composition (BallGroup, Ball structs),
// file handling (the scene is written with ofstream), std::map lookup tables.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <ctime>
#include <fstream>
#include <functional>
#include <iomanip>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "vec3.h"

class SceneGenerator {
public:
    // Build the scene text for a sentence. summary() then describes what was understood.
    std::string generate(const std::string& prompt) {
        reset();
        std::vector<std::string> words = tokenize(prompt);
        seed = std::hash<std::string>()(prompt);
        for (std::size_t i = 0; i < words.size(); i++) readWord(words[i]);
        closeGroup(false);
        if (groups.empty()) {               // nothing about balls: make a small default scene
            groups.push_back(BallGroup{1, 0.7, "glass", Colour(1, 1, 1), false, "glass"});
            groups.push_back(BallGroup{1, 0.5, "metal", Colour(0.8, 0.6, 0.2), false, "gold"});
            groups.push_back(BallGroup{1, 0.5, "matte", Colour(0.8, 0.2, 0.15), false, "red"});
        }
        if (surprise) seed = static_cast<std::size_t>(std::time(nullptr));
        return buildScene();
    }

    // Write the scene text to a file (file handling: ofstream).
    bool save(const std::string& sceneText, const std::string& path) const {
        std::ofstream out(path);
        if (!out) return false;
        out << sceneText;
        return static_cast<bool>(out);
    }

    const std::string& summary() const { return understood; }
    const std::vector<std::string>& ignoredWords() const { return ignored; }

private:
    struct BallGroup {
        int count;
        double radius;
        std::string kind;      // matte, metal, glass, bubble, light
        Colour colour;
        bool randomColour;
        std::string label;     // the words that described it, e.g. "big red shiny"
        std::string shape = "sphere";   // sphere, cube, pyramid, cylinder, cone, tetrahedron, gem, prism
    };
    struct Ball {
        Point3 centre;         // spheres: the centre; other shapes: the middle of the bottom
        double radius;         // half the width, used to keep shapes apart
        std::string material;
        std::string shape;
        double turn;           // degrees around the vertical axis
    };

    // ---- parsing state ----
    std::vector<BallGroup> groups;
    int pendingCount = -1;
    double pendingRadius = 0;
    std::string pendingKind;
    Colour pendingColour;
    bool pendingHasColour = false, pendingRandom = false, pendingShiny = false, pendingRough = false;
    bool pendingHasWords = false;
    std::string pendingLabel;
    std::string pendingShape;
    bool pendingPlural = false;

    bool floorMode = false;
    std::string floorType = "plain";       // plain, checker, mirror, none
    std::vector<Colour> floorColours;
    std::string sky = "day";               // day, sunset, night, space, cloudy
    std::string quality = "normal";        // quick, normal, hd
    bool surprise = false;
    std::size_t seed = 0;
    std::string understood;
    std::vector<std::string> ignored;

    void reset() {
        groups.clear();
        clearPending();
        floorMode = false;
        floorType = "plain";
        floorColours.clear();
        sky = "day";
        quality = "normal";
        surprise = false;
        understood.clear();
        ignored.clear();
        fuzzFor.clear();
    }

    void clearPending() {
        pendingCount = -1;
        pendingRadius = 0;
        pendingKind.clear();
        pendingColour = Colour(0, 0, 0);
        pendingHasColour = pendingRandom = pendingShiny = pendingRough = pendingHasWords = false;
        pendingLabel.clear();
        pendingShape.clear();
        pendingPlural = false;
    }

    // A short fingerprint of the words collected so far, to notice when a word changed something.
    std::string pendingKey() const {
        std::ostringstream k;
        k << pendingRadius << pendingKind << pendingColour << pendingHasColour << pendingRandom << pendingShiny << pendingRough;
        return k.str();
    }

    static std::vector<std::string> tokenize(const std::string& text) {
        std::vector<std::string> words;
        std::string word;
        for (char c : text) {
            if (std::isalnum(static_cast<unsigned char>(c))) {
                word += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            } else if (!word.empty()) {
                words.push_back(word);
                word.clear();
            }
        }
        if (!word.empty()) words.push_back(word);
        return words;
    }

    // ---- word tables ----
    static const std::map<std::string, int>& numberWords() {
        static const std::map<std::string, int> m = {
            {"a", 1}, {"an", 1}, {"one", 1}, {"single", 1}, {"two", 2}, {"pair", 2}, {"couple", 2},
            {"three", 3}, {"few", 3}, {"some", 3}, {"four", 4}, {"five", 5}, {"six", 6},
            {"seven", 7}, {"eight", 8}, {"nine", 9}, {"ten", 10}, {"several", 5}, {"dozen", 12},
            {"many", 30}, {"lots", 30}, {"bunch", 12}, {"hundred", 100}, {"hundreds", 150}};
        return m;
    }
    static const std::map<std::string, Colour>& colourWords() {
        static const std::map<std::string, Colour> m = {
            {"red", Colour(0.8, 0.1, 0.1)},      {"green", Colour(0.15, 0.6, 0.2)},
            {"blue", Colour(0.1, 0.25, 0.8)},    {"yellow", Colour(0.9, 0.8, 0.1)},
            {"orange", Colour(0.95, 0.45, 0.1)}, {"purple", Colour(0.45, 0.15, 0.7)},
            {"violet", Colour(0.55, 0.25, 0.8)}, {"pink", Colour(0.95, 0.45, 0.65)},
            {"white", Colour(0.9, 0.9, 0.9)},    {"black", Colour(0.03, 0.03, 0.03)},
            {"grey", Colour(0.45, 0.45, 0.45)},  {"gray", Colour(0.45, 0.45, 0.45)},
            {"cyan", Colour(0.1, 0.75, 0.8)},    {"teal", Colour(0.1, 0.5, 0.5)},
            {"brown", Colour(0.45, 0.25, 0.1)},  {"silver", Colour(0.85, 0.85, 0.88)}};
        return m;
    }
    static const std::map<std::string, double>& sizeWords() {
        static const std::map<std::string, double> m = {
            {"tiny", 0.18}, {"little", 0.3}, {"small", 0.3}, {"medium", 0.5},
            {"big", 0.8}, {"large", 0.8}, {"huge", 1.2}, {"giant", 1.5}, {"massive", 1.5}};
        return m;
    }
    // Which shape a noun names ("" if it is not a shape word).
    static std::string shapeNoun(const std::string& w) {
        static const std::map<std::string, std::string> m = {
            {"ball", "sphere"}, {"balls", "sphere"}, {"sphere", "sphere"}, {"spheres", "sphere"},
            {"orb", "sphere"}, {"orbs", "sphere"}, {"marble", "sphere"}, {"marbles", "sphere"},
            {"planet", "sphere"}, {"planets", "sphere"}, {"bubble", "sphere"}, {"bubbles", "sphere"},
            {"pearl", "sphere"}, {"pearls", "sphere"}, {"circle", "sphere"}, {"circles", "sphere"},
            {"cube", "cube"}, {"cubes", "cube"}, {"box", "cube"}, {"boxes", "cube"}, {"block", "cube"},
            {"blocks", "cube"}, {"dice", "cube"}, {"die", "cube"}, {"square", "cube"}, {"squares", "cube"},
            {"pyramid", "pyramid"}, {"pyramids", "pyramid"},
            {"cylinder", "cylinder"}, {"cylinders", "cylinder"}, {"tube", "cylinder"}, {"tubes", "cylinder"},
            {"pillar", "cylinder"}, {"pillars", "cylinder"}, {"column", "cylinder"}, {"columns", "cylinder"},
            {"can", "cylinder"}, {"cans", "cylinder"},
            {"cone", "cone"}, {"cones", "cone"},
            {"tetrahedron", "tetrahedron"}, {"tetrahedrons", "tetrahedron"}, {"tetrahedra", "tetrahedron"},
            {"triangle", "tetrahedron"}, {"triangles", "tetrahedron"},
            {"gem", "gem"}, {"gems", "gem"}, {"octahedron", "gem"}, {"octahedrons", "gem"}, {"jewel", "gem"}, {"jewels", "gem"},
            {"prism", "prism"}, {"prisms", "prism"}, {"wedge", "prism"}, {"wedges", "prism"}};
        auto it = m.find(w);
        return it == m.end() ? "" : it->second;
    }
    static bool isPluralNoun(const std::string& w) {
        return w == "dice" || w == "tetrahedra" || (w.size() > 1 && w.back() == 's');
    }
    static bool isFloorNoun(const std::string& w) {
        return w == "floor" || w == "ground" || w == "table" || w == "surface" || w == "plane" || w == "board";
    }

    // ---- reading one word ----
    void readWord(const std::string& w) {
        // sky and quality words work anywhere in the sentence
        if (w == "sunset" || w == "sunrise" || w == "dusk" || w == "evening") { sky = "sunset"; return; }
        if (w == "night" || w == "midnight" || w == "moon" || w == "moonlight") { sky = "night"; return; }
        if (w == "space" || w == "floating" || w == "void") { sky = "space"; floorType = "none"; return; }
        if (w == "cloudy" || w == "foggy" || w == "overcast") { sky = "cloudy"; return; }
        if (w == "day" || w == "noon" || w == "sunny" || w == "morning") { sky = "day"; return; }
        if (w == "hd" || w == "detailed" || w == "hq") { quality = "hd"; return; }
        if (w == "quick" || w == "fast" || w == "draft") { quality = "quick"; return; }
        if (w == "random" || w == "surprise") { surprise = true; return; }

        // floor words
        if (w == "on" || w == "over" || w == "above" || w == "across") { closeGroup(false); floorMode = true; return; }
        if (w == "checker" || w == "checkered" || w == "chess" || w == "checkerboard" || w == "chessboard") {
            if (floorType != "none") floorType = "checker";
            return;
        }
        if (w == "grass" || w == "lawn") { floorType = "plain"; floorColours = {Colour(0.2, 0.45, 0.12)}; return; }
        if (w == "sand" || w == "desert" || w == "beach") { floorType = "plain"; floorColours = {Colour(0.85, 0.68, 0.42)}; return; }
        if (w == "snow" || w == "ice") { floorType = "plain"; floorColours = {Colour(0.92, 0.94, 0.98)}; return; }
        if (w == "wood" || w == "wooden") { floorType = "plain"; floorColours = {Colour(0.5, 0.3, 0.15)}; return; }
        if (w == "lake" || w == "ocean" || w == "sea") { floorType = "mirror"; floorColours = {Colour(0.35, 0.55, 0.7)}; return; }
        if (floorMode) {
            if (isFloorNoun(w)) { floorMode = false; return; }
            if (w == "mirror" || w == "shiny" || w == "glossy" || w == "polished" || w == "metal" || w == "water") {
                floorType = "mirror";
                return;
            }
            auto c = colourWords().find(w);
            if (c != colourWords().end()) { floorColours.push_back(c->second); return; }
            if (w == "the" || w == "a" || w == "an" || w == "top" || w == "of") return;
            floorMode = false;   // anything else ends the floor description; read it normally
        }

        std::string before = pendingKey();
        std::size_t groupsBefore = groups.size();
        readBallWord(w);
        if (groups.size() == groupsBefore && pendingKey() != before) pendingLabel += (pendingLabel.empty() ? "" : " ") + w;
    }

    // Words about the balls themselves: numbers, sizes, colours, materials and the noun.
    void readBallWord(const std::string& w) {
        if (w == "and" || w == "with" || w == "plus") { closeGroup(false); return; }
        auto n = numberWords().find(w);
        bool isDigits = !w.empty() && std::all_of(w.begin(), w.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); });
        if (n != numberWords().end() || isDigits) {
            if (pendingHasWords) closeGroup(false);   // "3 glass 2 gold balls": a new number starts a new group
            int value = isDigits ? std::atoi(w.substr(0, 4).c_str()) : n->second;
            pendingCount = (pendingCount > 0 && w == "hundred") ? pendingCount * 100 : value;
            return;
        }
        auto s = sizeWords().find(w);
        if (s != sizeWords().end()) { pendingRadius = s->second; pendingHasWords = true; return; }
        auto c = colourWords().find(w);
        if (c != colourWords().end()) {
            pendingColour = c->second;
            pendingHasColour = true;
            pendingHasWords = true;
            if (w == "silver" && pendingKind.empty()) pendingKind = "metal";
            return;
        }
        if (w == "glass" || w == "crystal" || w == "clear" || w == "transparent") { pendingKind = "glass"; pendingHasWords = true; return; }
        if (w == "diamond" || w == "diamonds") {    // a material, and a gem shape unless a noun follows
            pendingKind = "diamond";
            if (pendingShape.empty()) pendingShape = "gem";
            if (w == "diamonds") pendingPlural = true;
            pendingHasWords = true;
            return;
        }
        if (w == "water") { pendingKind = "water"; pendingHasWords = true; return; }
        if (w == "gold" || w == "golden") { pendingKind = "metal"; pendingColour = Colour(0.85, 0.65, 0.2); pendingHasColour = true; pendingHasWords = true; return; }
        if (w == "copper" || w == "bronze") { pendingKind = "metal"; pendingColour = Colour(0.75, 0.42, 0.25); pendingHasColour = true; pendingHasWords = true; return; }
        if (w == "chrome" || w == "mirror" || w == "steel" || w == "metal" || w == "metallic" || w == "iron") {
            pendingKind = "metal";
            if (!pendingHasColour) pendingColour = Colour(0.85, 0.85, 0.88);
            pendingHasWords = true;
            return;
        }
        if (w == "shiny" || w == "glossy" || w == "polished") { pendingShiny = true; pendingHasWords = true; return; }
        if (w == "rough" || w == "brushed" || w == "frosted") { pendingRough = true; pendingHasWords = true; return; }
        if (w == "matte" || w == "plastic" || w == "rubber" || w == "clay") { pendingKind = "matte"; pendingHasWords = true; return; }
        if (w == "glowing" || w == "glow" || w == "neon" || w == "lit" || w == "light" || w == "lights" || w == "lamp" || w == "lamps" || w == "fire") {
            pendingKind = "light";
            pendingHasWords = true;
            return;
        }
        if (w == "colourful" || w == "colorful" || w == "rainbow" || w == "coloured" || w == "colored") { pendingRandom = true; pendingHasWords = true; return; }
        std::string shape = shapeNoun(w);
        if (!shape.empty()) {
            if (w == "bubble" || w == "bubbles") pendingKind = "bubble";
            pendingShape = shape;
            pendingHasWords = true;
            closeGroup(isPluralNoun(w));
            return;
        }
        static const char* skip[] = {"the", "of", "in", "at", "to", "is", "are", "under", "sky", "scene",
                                     "render", "make", "draw", "show", "me", "image", "picture", "very", "time", "each", "other", "next", "near", "it", "them", "together"};
        for (const char* k : skip) if (w == k) return;
        ignored.push_back(w);
    }

    // Finish the group of words read so far and turn it into a BallGroup.
    void closeGroup(bool plural) {
        if (!pendingHasWords && pendingCount < 0) return;
        BallGroup g;
        plural = plural || pendingPlural;
        g.count = pendingCount > 0 ? pendingCount : (plural ? 3 : 1);
        g.count = std::min(g.count, 300);
        g.radius = pendingRadius > 0 ? pendingRadius : (g.count > 20 ? 0.35 : 0.5);
        g.kind = pendingKind.empty() ? (pendingShiny ? "metal" : "matte") : pendingKind;
        g.randomColour = pendingRandom || (!pendingHasColour && g.kind == "matte");
        g.colour = pendingHasColour ? pendingColour : Colour(0.9, 0.9, 0.9);
        g.label = pendingLabel;
        g.shape = (pendingShape.empty() || g.kind == "bubble") ? "sphere" : pendingShape;
        groups.push_back(g);
        fuzzFor.push_back(pendingRough ? 0.35 : (pendingShiny ? 0.0 : 0.08));
        clearPending();
    }
    std::vector<double> fuzzFor;   // one fuzz value per group (rough / shiny)

    // ---- building the scene ----
    std::string buildScene() {
        std::mt19937 rng(static_cast<unsigned>(seed));
        std::uniform_real_distribution<double> uni(0.0, 1.0);
        auto rnd = [&]() { return uni(rng); };

        std::ostringstream out;
        out << std::fixed << std::setprecision(3);
        out << "# Generated by RayCraft's SceneGenerator\n";

        // materials, one per group (random-colour groups get one per ball)
        std::vector<std::string> ballMaterial;
        std::vector<double> ballRadius;
        std::vector<std::string> ballShape;
        std::ostringstream mats;
        mats << std::fixed << std::setprecision(3);
        int matId = 0;
        bool anyLight = false;
        for (std::size_t gi = 0; gi < groups.size(); gi++) {
            const BallGroup& g = groups[gi];
            double fuzz = gi < fuzzFor.size() ? fuzzFor[gi] : 0.08;
            std::string shared;
            for (int k = 0; k < g.count; k++) {
                if (k == 0 || g.randomColour) {
                    Colour col = g.colour;
                    if (g.randomColour) col = randomColour(rnd);
                    shared = "m" + std::to_string(matId++);
                    mats << "material " << shared << ' ';
                    if (g.kind == "metal") mats << "metal " << col << ' ' << fuzz;
                    else if (g.kind == "glass" || g.kind == "bubble") mats << "dielectric 1.5";
                    else if (g.kind == "diamond") mats << "dielectric 2.4";
                    else if (g.kind == "water") mats << "dielectric 1.33";
                    else if (g.kind == "light") { mats << "light " << (g.randomColour || !groupHasColour(g) ? Colour(1.0, 0.75, 0.4) : col) << (groupHasColour(g) ? " 1.6" : " 3"); anyLight = true; }
                    else mats << "lambertian " << col;
                    mats << '\n';
                    if (g.kind == "bubble") mats << "material " << shared << "_air dielectric 0.667\n";
                }
                ballMaterial.push_back(shared + (g.kind == "bubble" ? "|bubble" : ""));
                ballRadius.push_back(g.radius * (0.9 + 0.2 * rnd()));
                ballShape.push_back(g.shape);
            }
        }

        // place the balls: a row for a few, a scattered field for many
        std::vector<Ball> balls;
        int n = static_cast<int>(ballRadius.size());
        double maxR = *std::max_element(ballRadius.begin(), ballRadius.end());
        double halfWidth, depth;
        if (n <= 7) {
            double width = 0;
            for (double r : ballRadius) width += 2 * r;
            width += 0.3 * (n - 1);
            double x = -width / 2;
            for (int i = 0; i < n; i++) {
                double r = ballRadius[i];
                x += r;
                double z = (rnd() - 0.5) * 0.6 * r;
                double y = ballShape[i] == "sphere" ? r : 0;
                balls.push_back(Ball{Point3(x, y, z), r, ballMaterial[i], ballShape[i], rnd() * 90});
                x += r + 0.3;
            }
            halfWidth = width / 2;
            depth = maxR;
        } else {
            double area = 0;
            for (double r : ballRadius) area += (2 * r + 0.25) * (2 * r + 0.25);
            double side = std::sqrt(area) * 1.25;
            std::vector<int> order(n);
            for (int i = 0; i < n; i++) order[i] = i;
            std::sort(order.begin(), order.end(), [&](int a, int b) { return ballRadius[a] > ballRadius[b]; });
            for (int i : order) {
                double r = ballRadius[i];
                for (int attempt = 0; attempt < 300; attempt++) {
                    Point3 c((rnd() - 0.5) * side, r, (rnd() - 0.5) * side);
                    bool clear = true;
                    for (const Ball& b : balls)
                        if ((Point3(b.centre.x(), 0, b.centre.z()) - Point3(c.x(), 0, c.z())).length() < b.radius + r + 0.03) { clear = false; break; }
                    if (clear) {
                        if (ballShape[i] != "sphere") c = Point3(c.x(), 0, c.z());
                        balls.push_back(Ball{c, r, ballMaterial[i], ballShape[i], rnd() * 90});
                        break;
                    }
                }
            }
            halfWidth = side / 2;
            depth = side / 2;
        }

        // camera: far enough back that every ball fits, slightly above, looking a little down
        double distance = (halfWidth + 0.4) / 0.476 + depth * 0.6 + 1.0;
        Point3 from(0, maxR + 0.18 * distance, distance);
        Point3 at(0, maxR * 0.7, 0);
        int width = quality == "quick" ? 400 : (quality == "hd" ? 1600 : 800);
        int samples = quality == "quick" ? 40 : (quality == "hd" ? 400 : 200);
        if (sky == "night" || sky == "space") samples *= 2;   // small lights need more rays to look smooth
        out << "image " << width << " 16 9\n";
        out << "quality " << samples << " 20\n";
        out << "camera " << from << "  " << at << "  30\n";
        out << "lens 0.3 " << (from - at).length() << "\n";

        // sky and the big lights that go with it
        if (sky == "sunset")      out << "sky 0.25 0.3 0.6  1.0 0.55 0.25\n";
        else if (sky == "night")  out << "sky 0.0 0.0 0.02  0.02 0.03 0.08\n";
        else if (sky == "space")  out << "sky 0 0 0  0 0 0\n";
        else if (sky == "cloudy") out << "sky 0.6 0.62 0.66  0.85 0.85 0.85\n";

        out << "\n" << mats.str();
        if (sky == "sunset") out << "material sun light 1.0 0.6 0.3 6\n";
        if (sky == "night" || sky == "space") out << "material moon light 1.0 0.95 0.85 " << (anyLight ? 2 : 4) << "\n";

        // floor
        if (floorType != "none") {
            Colour a = floorColours.size() > 0 ? floorColours[0] : Colour(0.5, 0.5, 0.5);
            if (floorType == "checker") {
                Colour b = floorColours.size() > 1 ? floorColours[1] : (floorColours.size() == 1 ? Colour(0.9, 0.9, 0.9) : Colour(0.08, 0.08, 0.08));
                if (floorColours.empty()) a = Colour(0.9, 0.9, 0.9);
                out << "material floor checker " << a << "  " << b << "  " << std::max(0.5, halfWidth / 5) << "\n";
            } else if (floorType == "mirror") {
                if (floorColours.empty()) a = Colour(0.8, 0.8, 0.82);
                out << "material floor metal " << a << " 0.02\n";
            } else {
                out << "material floor lambertian " << a << "\n";
            }
            out << "\nplane 0 0 0  0 1 0  floor\n";
        } else {
            out << "\n";
        }

        if (sky == "sunset") out << "sphere " << Point3(distance * 0.4, 1.5, -distance * 3 - 20) << " " << 1.5 + distance * 0.06 << " sun\n";
        if (sky == "night" || sky == "space")
            out << "sphere " << Point3(-distance * 0.6, distance * 0.7 + 4, -distance * 1.2 - 6) << " " << distance * 0.25 + 1.5 << " moon\n";

        for (const Ball& b : balls) {
            std::size_t bar = b.material.find('|');
            std::string mat = b.material.substr(0, bar);
            double r = b.radius;
            if (b.shape == "sphere") {
                out << "sphere " << b.centre << ' ' << r << ' ' << mat << '\n';
                if (bar != std::string::npos) out << "sphere " << b.centre << ' ' << r * 0.9 << ' ' << mat << "_air\n";
            } else if (b.shape == "cylinder") {
                out << "cylinder " << b.centre << ' ' << r * 0.8 << ' ' << r * 2.0 << ' ' << mat << '\n';
            } else if (b.shape == "cone") {
                out << "cone " << b.centre << ' ' << r << ' ' << r * 2.2 << ' ' << mat << '\n';
            } else {
                double size = b.shape == "cube" ? r * 1.5 : (b.shape == "prism" ? r * 1.6 : r * 2.0);
                out << b.shape << ' ' << b.centre << ' ' << size << ' ' << b.turn << ' ' << mat << '\n';
            }
        }

        describe(static_cast<int>(balls.size()), n);
        return out.str();
    }

    static bool groupHasColour(const BallGroup& g) { return !(g.colour.x() > 0.89 && g.colour.y() > 0.89 && g.colour.z() > 0.89); }

    template <typename Rnd>
    static Colour randomColour(Rnd& rnd) {
        // bright, saturated colours: pick a hue, keep one channel low
        double h = rnd() * 6;
        double f = h - std::floor(h);
        switch (static_cast<int>(h)) {
            case 0: return Colour(0.9, 0.9 * f, 0.1);
            case 1: return Colour(0.9 * (1 - f), 0.9, 0.1);
            case 2: return Colour(0.1, 0.9, 0.9 * f);
            case 3: return Colour(0.1, 0.9 * (1 - f), 0.9);
            case 4: return Colour(0.9 * f, 0.1, 0.9);
            default: return Colour(0.9, 0.1, 0.9 * (1 - f));
        }
    }

    void describe(int placed, int asked) {
        std::ostringstream d;
        for (std::size_t i = 0; i < groups.size(); i++) {
            const BallGroup& g = groups[i];
            if (i) d << ", ";
            std::string label = g.label.empty() ? (g.randomColour ? "colourful" : g.kind) : g.label;
            std::string noun = g.kind == "bubble" ? "bubble" : (g.shape == "sphere" ? "ball" : g.shape);
            if (g.label.empty() && g.kind == "bubble") label = "glass";
            d << g.count << ' ' << label << ' ' << noun << (g.count == 1 ? "" : "s");
        }
        d << " | floor: " << (floorType == "none" ? "none" : floorType) << " | sky: " << sky << " | quality: " << quality;
        if (placed < asked) d << " | only " << placed << " of " << asked << " objects fitted";
        understood = d.str();
    }
};
