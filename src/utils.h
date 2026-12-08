// utils.h - constants and random numbers shared by the whole program.
#pragma once

#include <limits>
#include <random>

const double INF = std::numeric_limits<double>::infinity();
const double PI = 3.1415926535897932385;

inline double degreesToRadians(double degrees) { return degrees * PI / 180.0; }

// Random number in [0, 1). Each thread gets its own generator, so threads never fight over it.
inline double randomDouble() {
    thread_local std::mt19937 generator(std::random_device{}());
    thread_local std::uniform_real_distribution<double> distribution(0.0, 1.0);
    return distribution(generator);
}

// Random number in [lo, hi).
inline double randomDouble(double lo, double hi) { return lo + (hi - lo) * randomDouble(); }
