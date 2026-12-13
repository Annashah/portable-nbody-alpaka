// TODO: the alpaka version -- ONE kernel source, several backends.
//
// Requirements: alpaka installed (needs C++20) and `-DNBODY_ENABLE_ALPAKA=ON`
// plus the backend switches from the alpaka docs, e.g. the CPU OpenMP backend and the
// CUDA backend. Check the install page of the alpaka version you use for exact
// CMake option names; they differ between releases.
//
// Suggested steps (get each one working before the next):
//   1. Copy the vector-add example from the alpaka repo, build it, run it on a CPU backend.
//   2. Port nbody::accel_i into a kernel functor: one thread (work item) per body i.
//   3. Add the integration (velocity/position update) as a second kernel or fuse it.
//   4. Select the accelerator at compile time (a type alias) so the same file builds for
//      serial CPU, OpenMP and CUDA. Keep that choice in one place.
//   5. Time only the step loop, print with nbody::report("alpaka-<backend>", ...).
//   6. Check the energy against the serial result (tests/check_consistency.py shows how).
//
// This file is intentionally a stub so the project configures before alpaka is working.
#include <cstdio>

int main() {
    std::fprintf(stderr, "nbody_alpaka: not implemented yet (see TODO in src/alpaka/nbody_alpaka.cpp)\n");
    return 1;
}
