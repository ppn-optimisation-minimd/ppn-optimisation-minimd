// Contrôle indépendant : compare les forces, l'énergie et le viriel calculés
// avec la liste de voisins (cellules ou force brute) à un calcul direct en
// O(N^2) sur une configuration perturbée aléatoirement.

#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

namespace {

double periodicDelta(double d, double L, double halfL) {
    if (d > halfL) return d - L;
    if (d < -halfL) return d + L;
    return d;
}

bool runCase(int n, double cutoff, double skin, bool expectCells) {
    Params p;
    p.nx = n;
    p.ny = n;
    p.nz = n;
    p.nsteps = 0;
    p.dt = 0.005;
    p.temperature = 1.44;
    p.density = 0.8442;
    p.neighborEvery = 20;
    p.cutoff = cutoff;
    p.skin = skin;
    p.thermoEvery = 0;
    p.epsilon = 1.3;
    p.sigma = 0.9;

    System s = initializeSystem(p);
    if (s.useCells != expectCells) {
        std::printf("FAIL: chemin de voisinage inattendu (useCells=%d)\n",
                    static_cast<int>(s.useCells));
        return false;
    }

    std::mt19937_64 rng(987654321ULL);
    std::uniform_real_distribution<double> displacement(-0.04, 0.04);
    for (std::size_t i = 0; i < s.N; ++i) {
        s.x[i] += displacement(rng);
        s.y[i] += displacement(rng);
        s.z[i] += displacement(rng);
        s.x[i] -= s.Lx * std::floor(s.x[i] / s.Lx);
        s.y[i] -= s.Ly * std::floor(s.y[i] / s.Ly);
        s.z[i] -= s.Lz * std::floor(s.z[i] / s.Lz);
    }

    buildNeighborList(s);

    double energyList = 0.0;
    double virialList = 0.0;
    computeForces(s, energyList, virialList);

    std::vector<double> bx(s.N, 0.0), by(s.N, 0.0), bz(s.N, 0.0);
    double energyDirect = 0.0;
    double virialDirect = 0.0;
    const double halfLx = 0.5 * s.Lx;
    const double halfLy = 0.5 * s.Ly;
    const double halfLz = 0.5 * s.Lz;
    const double rc2 = cutoff * cutoff;
    const double epsilon = s.p.epsilon;
    const double sigma2 = s.p.sigma * s.p.sigma;

    for (std::size_t i = 0; i < s.N; ++i) {
        for (std::size_t j = i + 1; j < s.N; ++j) {
            const double dx =
                periodicDelta(s.x[j] - s.x[i], s.Lx, halfLx);
            const double dy =
                periodicDelta(s.y[j] - s.y[i], s.Ly, halfLy);
            const double dz =
                periodicDelta(s.z[j] - s.z[i], s.Lz, halfLz);
            const double r2 = dx * dx + dy * dy + dz * dz;
            if (r2 < rc2 && r2 > 0.0) {
                const double ir2 = 1.0 / r2;
                const double s2 = sigma2 * ir2;
                const double s6 = s2 * s2 * s2;
                const double s12 = s6 * s6;
                const double common = 2.0 * s12 - s6;
                energyDirect += 4.0 * epsilon * (s12 - s6);
                virialDirect += 24.0 * epsilon * common;
                const double fscalar = 24.0 * epsilon * common * ir2;
                bx[i] -= fscalar * dx;
                by[i] -= fscalar * dy;
                bz[i] -= fscalar * dz;
                bx[j] += fscalar * dx;
                by[j] += fscalar * dy;
                bz[j] += fscalar * dz;
            }
        }
    }

    double maxForceDiff = 0.0;
    for (std::size_t i = 0; i < s.N; ++i) {
        maxForceDiff = std::max(maxForceDiff, std::fabs(s.fx[i] - bx[i]));
        maxForceDiff = std::max(maxForceDiff, std::fabs(s.fy[i] - by[i]));
        maxForceDiff = std::max(maxForceDiff, std::fabs(s.fz[i] - bz[i]));
    }
    const double energyDiff = std::fabs(energyList - energyDirect);
    const double virialDiff = std::fabs(virialList - virialDirect);

    const bool ok = (maxForceDiff < 1.0e-10) &&
                    (energyDiff < 1.0e-9) &&
                    (virialDiff < 1.0e-8);
    std::printf(
        "%s n=%d cells=%d N=%zu max|df|=%.3e dU=%.3e dW=%.3e\n",
        ok ? "PASS" : "FAIL", n, static_cast<int>(s.useCells), s.N,
        maxForceDiff, energyDiff, virialDiff);
    return ok;
}

} // namespace

int main() {
    bool ok = true;
    ok = runCase(6, 2.0, 0.3, true) && ok;   // chemin cellules
    ok = runCase(4, 2.0, 0.3, false) && ok;  // chemin force brute
    return ok ? 0 : 1;
}
