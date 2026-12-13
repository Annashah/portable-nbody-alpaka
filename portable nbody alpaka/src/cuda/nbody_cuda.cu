// TODO (Saturday evening, on the rented GPU): plain CUDA baseline.
//
// Goal: the SAME physics as nbody::accel_i in src/common/nbody.hpp, so results match
// the serial version within floating-point tolerance.
//
// Suggested steps:
//   1. cudaMalloc/cudaMemcpy the SoA arrays (x,y,z,vx,vy,vz,m).
//   2. One thread per body i; loop over all j (this is the naive version).
//   3. Optimisation 1: tile j through shared memory (blockDim.x bodies per tile).
//   4. Time with cudaEvent_t around the step loop only (exclude copies), then copy
//      back and compute the energy on the host with nbody::total_energy.
//   5. Print the result with nbody::report("cuda", p, 1, seconds, e0, e1).
//
// This file is intentionally a stub so `-DNBODY_ENABLE_CUDA=ON` configures cleanly.
#include <cstdio>

int main() {
    std::fprintf(stderr, "nbody_cuda: not implemented yet (see TODO in src/cuda/nbody_cuda.cu)\n");
    return 1;
}
