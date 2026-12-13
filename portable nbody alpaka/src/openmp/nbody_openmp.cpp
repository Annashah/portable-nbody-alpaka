// OpenMP CPU baseline. Same maths as the serial version; only the i-loops are parallel.
// Thread count: export OMP_NUM_THREADS=<k> before running.
#include <omp.h>

#include "nbody.hpp"

int main(int argc, char** argv) {
    const nbody::Params p = nbody::parse_args(argc, argv);
    nbody::Bodies b(p.n);
    nbody::init(b, p.seed);

    const double e0 = p.energy ? nbody::total_energy(b, p.eps) : 0.0;

    std::vector<float> ax(p.n), ay(p.n), az(p.n);
    const auto t0 = nbody::Clock::now();
    for (int step = 0; step < p.steps; ++step) {
#pragma omp parallel for schedule(static)
        for (int i = 0; i < p.n; ++i) {
            nbody::accel_i(b, i, p.eps, ax[i], ay[i], az[i]);
        }
#pragma omp parallel for schedule(static)
        for (int i = 0; i < p.n; ++i) {
            b.vx[i] += ax[i] * p.dt;
            b.vy[i] += ay[i] * p.dt;
            b.vz[i] += az[i] * p.dt;
            b.x[i] += b.vx[i] * p.dt;
            b.y[i] += b.vy[i] * p.dt;
            b.z[i] += b.vz[i] * p.dt;
        }
    }
    const double seconds = nbody::seconds_since(t0);

    const double e1 = p.energy ? nbody::total_energy(b, p.eps) : 0.0;
    nbody::report("openmp", p, omp_get_max_threads(), seconds, e0, e1);
    return 0;
}
