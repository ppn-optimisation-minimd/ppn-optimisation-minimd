// Simulation.cpp — Lennard-Jones molecular dynamics (single thread, C++17)
#include "Simulation.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>

namespace {
inline double nowSec() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

// Minimum-image displacement component along one periodic direction.
inline double minImage(double d, double L) {
    return d - L * std::round(d / L);
}
}  // namespace

Simulation::Simulation(const Params& p_) : p(p_) {
    N = 4 * p.nx * p.ny * p.nz;
    a = std::cbrt(4.0 / p.density);
    Lx = a * p.nx;
    Ly = a * p.ny;
    Lz = a * p.nz;
    rc2 = p.rc * p.rc;
    rcSkin2 = (p.rc + p.skin) * (p.rc + p.skin);
    // Choose the number of cells per dimension so that the cells tile the box
    // exactly and each cell is at least rc+skin wide. This keeps the periodic
    // seam aligned so the 27-cell search is complete.
    const double target = p.rc + p.skin;
    ncx = (int)std::floor(Lx / target);
    ncy = (int)std::floor(Ly / target);
    ncz = (int)std::floor(Lz / target);
    if (ncx < 1) ncx = 1;
    if (ncy < 1) ncy = 1;
    if (ncz < 1) ncz = 1;
    cellSizeX = Lx / ncx;
    cellSizeY = Ly / ncy;
    cellSizeZ = Lz / ncz;
}

void Simulation::initialize() {
    pos.resize(N);
    vel.resize(N);
    force.resize(N);

    // FCC lattice: 4 atoms per cubic cell of side a.
    const double h = 0.5 * a;
    int idx = 0;
    for (int iz = 0; iz < p.nz; ++iz) {
        const double bz = iz * a;
        for (int iy = 0; iy < p.ny; ++iy) {
            const double by = iy * a;
            for (int ix = 0; ix < p.nx; ++ix) {
                const double bx = ix * a;
                pos[idx++] = {bx,     by,     bz};
                pos[idx++] = {bx,     by + h, bz + h};
                pos[idx++] = {bx + h, by,     bz + h};
                pos[idx++] = {bx + h, by + h, bz};
            }
        }
    }

    // Velocities: Maxwell-Boltzmann (each component ~ N(0, sqrt(T0))),
    // remove the center-of-mass velocity, then scale so that T == T0 exactly.
    std::mt19937 rng(rngSeed);
    std::normal_distribution<double> gauss(0.0, std::sqrt(p.T0));
    double px = 0.0, py = 0.0, pz = 0.0;
    for (int i = 0; i < N; ++i) {
        vel[i].x = gauss(rng);
        vel[i].y = gauss(rng);
        vel[i].z = gauss(rng);
        px += vel[i].x;
        py += vel[i].y;
        pz += vel[i].z;
    }
    px /= N;
    py /= N;
    pz /= N;
    for (int i = 0; i < N; ++i) {
        vel[i].x -= px;
        vel[i].y -= py;
        vel[i].z -= pz;
    }
    double v2 = 0.0;
    for (int i = 0; i < N; ++i)
        v2 += vel[i].x * vel[i].x + vel[i].y * vel[i].y + vel[i].z * vel[i].z;
    // The COM was removed, leaving 3(N-1) degrees of freedom; scale the
    // velocities so that this kinetic temperature equals T0.
    const double T = v2 / (3.0 * (N - 1));
    const double s = std::sqrt(p.T0 / T);
    for (int i = 0; i < N; ++i) {
        vel[i].x *= s;
        vel[i].y *= s;
        vel[i].z *= s;
    }
}

void Simulation::buildNeighborList() {
    const double t0 = nowSec();
    const int ncells = ncx * ncy * ncz;
    const int xy = ncx * ncy;

    // Cell of each atom (clamped to the last cell for safety).
    auto cellOf = [&](const Particle& pt) {
        int cx = (int)(pt.x / cellSizeX);
        int cy = (int)(pt.y / cellSizeY);
        int cz = (int)(pt.z / cellSizeZ);
        if (cx >= ncx) cx = ncx - 1;
        if (cy >= ncy) cy = ncy - 1;
        if (cz >= ncz) cz = ncz - 1;
        return cz * xy + cy * ncx + cx;
    };

    // 1) Cell decomposition (CSR).
    cellOffset.assign(ncells + 1, 0);
    for (int i = 0; i < N; ++i) cellOffset[cellOf(pos[i]) + 1]++;
    for (int c = 0; c < ncells; ++c) cellOffset[c + 1] += cellOffset[c];
    cellAtom.resize(N);
    {
        std::vector<int> cursor(cellOffset.begin(), cellOffset.end() - 1);
        for (int i = 0; i < N; ++i) cellAtom[cursor[cellOf(pos[i])]++] = i;
    }

    // 2) Neighbor list (CSR): atoms within rc+skin of each atom.
    //    Two passes (count, then fill) so the flat array can be sized.
    //    The neighbor cells are the distinct cells at most one away in each
    //    dimension (deduplicated, which matters when a box dimension has only
    //    1 or 2 cells and the periodic wrap would otherwise revisit a cell).
    auto neighborCells = [](int c, int n, int out[3]) -> int {
        if (n <= 1) {
            out[0] = c % n;
            return 1;
        }
        if (n == 2) {
            out[0] = c % n;
            out[1] = (c + 1) % n;
            return 2;
        }
        out[0] = (c - 1 + n) % n;
        out[1] = c % n;
        out[2] = (c + 1) % n;
        return 3;
    };

    neighOffset.assign(N + 1, 0);
    for (int i = 0; i < N; ++i) {
        const int ci = cellOf(pos[i]);
        const int cx = ci % ncx, cy = (ci / ncx) % ncy, cz = ci / xy;
        int cxx[3], cyy[3], czz[3];
        const int nxx = neighborCells(cx, ncx, cxx);
        const int nyy = neighborCells(cy, ncy, cyy);
        const int nzz = neighborCells(cz, ncz, czz);
        int count = 0;
        for (int az = 0; az < nzz; ++az)
            for (int ay = 0; ay < nyy; ++ay)
                for (int ax = 0; ax < nxx; ++ax) {
                    const int c2 = czz[az] * xy + cyy[ay] * ncx + cxx[ax];
                    for (int k = cellOffset[c2]; k < cellOffset[c2 + 1]; ++k) {
                        const int j = cellAtom[k];
                        if (j == i) continue;
                        const double ddx = minImage(pos[i].x - pos[j].x, Lx);
                        const double ddy = minImage(pos[i].y - pos[j].y, Ly);
                        const double ddz = minImage(pos[i].z - pos[j].z, Lz);
                        if (ddx * ddx + ddy * ddy + ddz * ddz < rcSkin2) ++count;
                    }
                }
        neighOffset[i + 1] = count;
    }
    for (int i = 0; i < N; ++i) neighOffset[i + 1] += neighOffset[i];
    neighIdx.resize(neighOffset[N]);
    {
        std::vector<int> cursor(neighOffset.begin(), neighOffset.end() - 1);
        for (int i = 0; i < N; ++i) {
            const int ci = cellOf(pos[i]);
            const int cx = ci % ncx, cy = (ci / ncx) % ncy, cz = ci / xy;
            int cxx[3], cyy[3], czz[3];
            const int nxx = neighborCells(cx, ncx, cxx);
            const int nyy = neighborCells(cy, ncy, cyy);
            const int nzz = neighborCells(cz, ncz, czz);
            int w = cursor[i];
            for (int az = 0; az < nzz; ++az)
                for (int ay = 0; ay < nyy; ++ay)
                    for (int ax = 0; ax < nxx; ++ax) {
                        const int c2 = czz[az] * xy + cyy[ay] * ncx + cxx[ax];
                        for (int k = cellOffset[c2]; k < cellOffset[c2 + 1]; ++k) {
                            const int j = cellAtom[k];
                            if (j == i) continue;
                            const double ddx = minImage(pos[i].x - pos[j].x, Lx);
                            const double ddy = minImage(pos[i].y - pos[j].y, Ly);
                            const double ddz = minImage(pos[i].z - pos[j].z, Lz);
                            if (ddx * ddx + ddy * ddy + ddz * ddz < rcSkin2)
                                neighIdx[w++] = j;
                        }
                    }
        }
    }
    t_neigh += nowSec() - t0;
#ifdef DEBUG_NEIGH
    {
        long long total = neighOffset[N];
        int minc = 1 << 30, maxc = 0;
        for (int i = 0; i < N; ++i) {
            const int c = neighOffset[i + 1] - neighOffset[i];
            if (c < minc) minc = c;
            if (c > maxc) maxc = c;
        }
        std::fprintf(stderr,
                     "[debug] N=%d total=%lld min=%d max=%d avg=%.2f ncells=%d\n",
                     N, total, minc, maxc, (double)total / N, ncx * ncy * ncz);
    }
#endif
}

void Simulation::computeForces() {
    const double t0 = nowSec();
    Utotal = 0.0;
    Wtotal = 0.0;
    const double eps = p.epsilon;
    const double sig2 = p.sigma * p.sigma;
    for (int i = 0; i < N; ++i) {
        double fx = 0.0, fy = 0.0, fz = 0.0;
        const double xi = pos[i].x, yi = pos[i].y, zi = pos[i].z;
        for (int k = neighOffset[i]; k < neighOffset[i + 1]; ++k) {
            const int j = neighIdx[k];
            const double dx = minImage(xi - pos[j].x, Lx);
            const double dy = minImage(yi - pos[j].y, Ly);
            const double dz = minImage(zi - pos[j].z, Lz);
            const double r2 = dx * dx + dy * dy + dz * dz;
            if (r2 >= rc2 || r2 <= 0.0) continue;
            const double inv2 = 1.0 / r2;
            const double s2 = sig2 * inv2;
            const double s6 = s2 * s2 * s2;
            const double s12 = s6 * s6;
            const double fscalar = 24.0 * eps * (2.0 * s12 - s6) * inv2;
            fx += fscalar * dx;
            fy += fscalar * dy;
            fz += fscalar * dz;
            Utotal += 4.0 * eps * (s12 - s6);
            Wtotal += 24.0 * eps * (2.0 * s12 - s6);
        }
        force[i].x = fx;
        force[i].y = fy;
        force[i].z = fz;
    }
    // Each pair is visited twice (once from each atom): halve the totals.
    Utotal *= 0.5;
    Wtotal *= 0.5;
    t_force += nowSec() - t0;
}

void Simulation::kickHalf() {
    const double h = 0.5 * p.dt;
    for (int i = 0; i < N; ++i) {
        vel[i].x += force[i].x * h;
        vel[i].y += force[i].y * h;
        vel[i].z += force[i].z * h;
    }
}

void Simulation::drift() {
    const double dt = p.dt;
    for (int i = 0; i < N; ++i) {
        pos[i].x += vel[i].x * dt;
        pos[i].y += vel[i].y * dt;
        pos[i].z += vel[i].z * dt;
        pos[i].x -= Lx * std::floor(pos[i].x / Lx);
        pos[i].y -= Ly * std::floor(pos[i].y / Ly);
        pos[i].z -= Lz * std::floor(pos[i].z / Lz);
    }
}

double Simulation::temperature() const {
    double v2 = 0.0;
    for (int i = 0; i < N; ++i)
        v2 += vel[i].x * vel[i].x + vel[i].y * vel[i].y + vel[i].z * vel[i].z;
    return v2 / (3.0 * N);
}

double Simulation::energyPerAtom() const { return Utotal / N; }

double Simulation::pressure() const {
    const double T = temperature();
    const double V = Lx * Ly * Lz;
    const double rho = (double)N / V;
    return rho * T + Wtotal / (3.0 * V);
}
