// Shared N-body definitions: parameters, deterministic initial conditions,
// the per-body force kernel and the energy diagnostic.
//
// Every backend (serial, OpenMP, CUDA, alpaka) must use the SAME maths and the
// SAME initial conditions so results can be compared. Keep this file the single
// source of truth for the physics.
#pragma once

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace nbody {

struct Params {
    int n = 4096;                 // number of bodies
    int steps = 10;               // number of integration steps
    float dt = 0.001f;            // time step
    float eps = 0.05f;            // gravitational softening
    std::uint64_t seed = 42;      // RNG seed for initial conditions
    bool energy = true;           // compute total energy before/after (O(N^2), host, double)
};

// Structure-of-arrays layout (friendly to vectorisation and GPUs).
struct Bodies {
    std::vector<float> x, y, z, vx, vy, vz, m;
    explicit Bodies(int n) : x(n), y(n), z(n), vx(n), vy(n), vz(n), m(n) {}
    int size() const { return static_cast<int>(x.size()); }
};

inline std::uint64_t splitmix64(std::uint64_t& s) {
    std::uint64_t z = (s += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

// Uniform float in [0, 1) using the top 24 bits.
inline float uniform01(std::uint64_t& s) {
    return static_cast<float>(splitmix64(s) >> 40) / 16777216.0f;
}

inline void init(Bodies& b, std::uint64_t seed) {
    std::uint64_t s = seed;
    const int n = b.size();
    for (int i = 0; i < n; ++i) {
        b.x[i] = uniform01(s) * 2.0f - 1.0f;
        b.y[i] = uniform01(s) * 2.0f - 1.0f;
        b.z[i] = uniform01(s) * 2.0f - 1.0f;
        b.vx[i] = (uniform01(s) - 0.5f) * 0.1f;
        b.vy[i] = (uniform01(s) - 0.5f) * 0.1f;
        b.vz[i] = (uniform01(s) - 0.5f) * 0.1f;
        b.m[i] = (0.5f + uniform01(s)) / static_cast<float>(n);
    }
}

// Acceleration of body i from all other bodies (direct O(N) sum for one i).
// Reference kernel: the CUDA and alpaka kernels should reproduce this maths.
inline void accel_i(const Bodies& b, int i, float eps, float& ax, float& ay, float& az) {
    const int n = b.size();
    const float xi = b.x[i], yi = b.y[i], zi = b.z[i];
    const float eps2 = eps * eps;
    float sx = 0.0f, sy = 0.0f, sz = 0.0f;
    for (int j = 0; j < n; ++j) {
        const float dx = b.x[j] - xi;
        const float dy = b.y[j] - yi;
        const float dz = b.z[j] - zi;
        const float r2 = dx * dx + dy * dy + dz * dz + eps2;
        const float inv_r = 1.0f / std::sqrt(r2);
        const float s = b.m[j] * inv_r * inv_r * inv_r;
        sx += dx * s;
        sy += dy * s;
        sz += dz * s;
    }
    ax = sx;
    ay = sy;
    az = sz;
}

// Total energy in double precision (diagnostic only, not timed).
inline double total_energy(const Bodies& b, float eps) {
    const int n = b.size();
    double ke = 0.0, pe = 0.0;
    const double eps2 = static_cast<double>(eps) * eps;
    for (int i = 0; i < n; ++i) {
        const double v2 = static_cast<double>(b.vx[i]) * b.vx[i] + static_cast<double>(b.vy[i]) * b.vy[i] +
                          static_cast<double>(b.vz[i]) * b.vz[i];
        ke += 0.5 * b.m[i] * v2;
        for (int j = i + 1; j < n; ++j) {
            const double dx = static_cast<double>(b.x[j]) - b.x[i];
            const double dy = static_cast<double>(b.y[j]) - b.y[i];
            const double dz = static_cast<double>(b.z[j]) - b.z[i];
            pe -= static_cast<double>(b.m[i]) * b.m[j] / std::sqrt(dx * dx + dy * dy + dz * dz + eps2);
        }
    }
    return ke + pe;
}

inline void usage(const char* prog) {
    std::fprintf(stderr, "usage: %s [--n N] [--steps S] [--seed X] [--no-energy]\n", prog);
}

inline Params parse_args(int argc, char** argv) {
    Params p;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--n") && i + 1 < argc) {
            p.n = std::atoi(argv[++i]);
        } else if (!std::strcmp(argv[i], "--steps") && i + 1 < argc) {
            p.steps = std::atoi(argv[++i]);
        } else if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) {
            p.seed = std::strtoull(argv[++i], nullptr, 10);
        } else if (!std::strcmp(argv[i], "--no-energy")) {
            p.energy = false;
        } else {
            usage(argv[0]);
            std::exit(2);
        }
    }
    if (p.n <= 0 || p.steps <= 0) {
        usage(argv[0]);
        std::exit(2);
    }
    return p;
}

// One JSON object per line -> results/raw/*.jsonl, parsed by scripts/plot_results.py.
// GFLOP/s uses the common convention of 20 flops per pairwise interaction.
inline void report(const char* backend, const Params& p, int threads, double seconds, double e0, double e1) {
    const double flops = 20.0 * static_cast<double>(p.n) * p.n * p.steps;
    std::printf(
        "{\"backend\":\"%s\",\"n\":%d,\"steps\":%d,\"threads\":%d,\"seconds\":%.6f,\"gflops\":%.3f,"
        "\"energy_initial\":%.9e,\"energy_final\":%.9e}\n",
        backend, p.n, p.steps, threads, seconds, flops / seconds / 1e9, e0, e1);
}

using Clock = std::chrono::steady_clock;
inline double seconds_since(Clock::time_point t0) {
    return std::chrono::duration<double>(Clock::now() - t0).count();
}

}  // namespace nbody
