#include "simulation.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <stdexcept>

namespace {

using Clock = std::chrono::steady_clock;

double secondsSince(const Clock::time_point& start) {
    return std::chrono::duration<double>(Clock::now() - start).count();
}

double kineticEnergySum(const System& s) {
    double sum = 0.0;
    for (std::size_t i = 0; i < s.N; ++i) {
        sum += s.vx[i] * s.vx[i] + s.vy[i] * s.vy[i] + s.vz[i] * s.vz[i];
    }
    return sum;
}

// Décalage minimum dans une boîte de longueur L. Les coordonnées sont dans
// [0,L) et la distance brute est au plus L, donc un seul ajustement suffit.
inline double minimumImage(double d, double L, double halfL) {
    if (d > halfL) {
        d -= L;
    } else if (d < -halfL) {
        d += L;
    }
    return d;
}

// Force brute pour les très petites boîtes (moins de 3 cellules par direction).
void buildNeighborListBruteForce(System& s, double rlist2) {
    const double halfLx = 0.5 * s.Lx;
    const double halfLy = 0.5 * s.Ly;
    const double halfLz = 0.5 * s.Lz;

    s.neighborStart.assign(s.N + 1, 0);

    for (std::size_t i = 0; i < s.N; ++i) {
        const double xi = s.x[i];
        const double yi = s.y[i];
        const double zi = s.z[i];
        std::size_t count = 0;
        for (std::size_t j = i + 1; j < s.N; ++j) {
            double dx = minimumImage(s.x[j] - xi, s.Lx, halfLx);
            double dy = minimumImage(s.y[j] - yi, s.Ly, halfLy);
            double dz = minimumImage(s.z[j] - zi, s.Lz, halfLz);
            const double r2 = dx * dx + dy * dy + dz * dz;
            if (r2 < rlist2) {
                ++count;
            }
        }
        s.neighborStart[i + 1] = count;
    }

    for (std::size_t i = 0; i < s.N; ++i) {
        s.neighborStart[i + 1] += s.neighborStart[i];
    }
    s.neighbors.resize(s.neighborStart[s.N]);

    std::vector<std::size_t> cursor(s.neighborStart.begin(),
                                    s.neighborStart.end() - 1);
    for (std::size_t i = 0; i < s.N; ++i) {
        const double xi = s.x[i];
        const double yi = s.y[i];
        const double zi = s.z[i];
        for (std::size_t j = i + 1; j < s.N; ++j) {
            double dx = minimumImage(s.x[j] - xi, s.Lx, halfLx);
            double dy = minimumImage(s.y[j] - yi, s.Ly, halfLy);
            double dz = minimumImage(s.z[j] - zi, s.Lz, halfLz);
            const double r2 = dx * dx + dy * dy + dz * dz;
            if (r2 < rlist2) {
                s.neighbors[cursor[i]++] = static_cast<int>(j);
            }
        }
    }
}

void buildNeighborListCells(System& s, double rlist2) {
    const double halfLx = 0.5 * s.Lx;
    const double halfLy = 0.5 * s.Ly;
    const double halfLz = 0.5 * s.Lz;
    const double invCx = static_cast<double>(s.ncx) / s.Lx;
    const double invCy = static_cast<double>(s.ncy) / s.Ly;
    const double invCz = static_cast<double>(s.ncz) / s.Lz;

    std::fill(s.cellHead.begin(), s.cellHead.end(), -1);
    for (std::size_t i = 0; i < s.N; ++i) {
        int cx = static_cast<int>(s.x[i] * invCx);
        int cy = static_cast<int>(s.y[i] * invCy);
        int cz = static_cast<int>(s.z[i] * invCz);
        if (cx < 0) cx = 0;
        if (cy < 0) cy = 0;
        if (cz < 0) cz = 0;
        if (cx >= s.ncx) cx = s.ncx - 1;
        if (cy >= s.ncy) cy = s.ncy - 1;
        if (cz >= s.ncz) cz = s.ncz - 1;
        const int cell = (cz * s.ncy + cy) * s.ncx + cx;
        s.cellNext[i] = s.cellHead[cell];
        s.cellHead[cell] = static_cast<int>(i);
    }

    s.neighborStart.assign(s.N + 1, 0);

    // Premier passage : compter les voisins j > i dans les 27 cellules.
    for (std::size_t i = 0; i < s.N; ++i) {
        const double xi = s.x[i];
        const double yi = s.y[i];
        const double zi = s.z[i];

        int cx = static_cast<int>(xi * invCx);
        int cy = static_cast<int>(yi * invCy);
        int cz = static_cast<int>(zi * invCz);
        if (cx < 0) cx = 0;
        if (cy < 0) cy = 0;
        if (cz < 0) cz = 0;
        if (cx >= s.ncx) cx = s.ncx - 1;
        if (cy >= s.ncy) cy = s.ncy - 1;
        if (cz >= s.ncz) cz = s.ncz - 1;

        std::size_t count = 0;
        for (int oz = -1; oz <= 1; ++oz) {
            int ccz = cz + oz;
            if (ccz < 0) ccz += s.ncz;
            else if (ccz >= s.ncz) ccz -= s.ncz;
            for (int oy = -1; oy <= 1; ++oy) {
                int ccy = cy + oy;
                if (ccy < 0) ccy += s.ncy;
                else if (ccy >= s.ncy) ccy -= s.ncy;
                for (int ox = -1; ox <= 1; ++ox) {
                    int ccx = cx + ox;
                    if (ccx < 0) ccx += s.ncx;
                    else if (ccx >= s.ncx) ccx -= s.ncx;

                    const int cell = (ccz * s.ncy + ccy) * s.ncx + ccx;
                    for (int j = s.cellHead[cell]; j != -1; j = s.cellNext[j]) {
                        if (static_cast<std::size_t>(j) <= i) {
                            continue;
                        }
                        double dx = minimumImage(s.x[j] - xi, s.Lx, halfLx);
                        double dy = minimumImage(s.y[j] - yi, s.Ly, halfLy);
                        double dz = minimumImage(s.z[j] - zi, s.Lz, halfLz);
                        const double r2 = dx * dx + dy * dy + dz * dz;
                        if (r2 < rlist2) {
                            ++count;
                        }
                    }
                }
            }
        }
        s.neighborStart[i + 1] = count;
    }

    for (std::size_t i = 0; i < s.N; ++i) {
        s.neighborStart[i + 1] += s.neighborStart[i];
    }
    s.neighbors.resize(s.neighborStart[s.N]);

    std::vector<std::size_t> cursor(s.neighborStart.begin(),
                                    s.neighborStart.end() - 1);

    // Second passage : remplir les listes.
    for (std::size_t i = 0; i < s.N; ++i) {
        const double xi = s.x[i];
        const double yi = s.y[i];
        const double zi = s.z[i];

        int cx = static_cast<int>(xi * invCx);
        int cy = static_cast<int>(yi * invCy);
        int cz = static_cast<int>(zi * invCz);
        if (cx < 0) cx = 0;
        if (cy < 0) cy = 0;
        if (cz < 0) cz = 0;
        if (cx >= s.ncx) cx = s.ncx - 1;
        if (cy >= s.ncy) cy = s.ncy - 1;
        if (cz >= s.ncz) cz = s.ncz - 1;

        for (int oz = -1; oz <= 1; ++oz) {
            int ccz = cz + oz;
            if (ccz < 0) ccz += s.ncz;
            else if (ccz >= s.ncz) ccz -= s.ncz;
            for (int oy = -1; oy <= 1; ++oy) {
                int ccy = cy + oy;
                if (ccy < 0) ccy += s.ncy;
                else if (ccy >= s.ncy) ccy -= s.ncy;
                for (int ox = -1; ox <= 1; ++ox) {
                    int ccx = cx + ox;
                    if (ccx < 0) ccx += s.ncx;
                    else if (ccx >= s.ncx) ccx -= s.ncx;

                    const int cell = (ccz * s.ncy + ccy) * s.ncx + ccx;
                    for (int j = s.cellHead[cell]; j != -1; j = s.cellNext[j]) {
                        if (static_cast<std::size_t>(j) <= i) {
                            continue;
                        }
                        double dx = minimumImage(s.x[j] - xi, s.Lx, halfLx);
                        double dy = minimumImage(s.y[j] - yi, s.Ly, halfLy);
                        double dz = minimumImage(s.z[j] - zi, s.Lz, halfLz);
                        const double r2 = dx * dx + dy * dy + dz * dz;
                        if (r2 < rlist2) {
                            s.neighbors[cursor[i]++] = j;
                        }
                    }
                }
            }
        }
    }
}

void firstHalfKickAndDrift(System& s) {
    const double halfDt = 0.5 * s.p.dt;
    const double dt = s.p.dt;
    const double invLx = 1.0 / s.Lx;
    const double invLy = 1.0 / s.Ly;
    const double invLz = 1.0 / s.Lz;

    for (std::size_t i = 0; i < s.N; ++i) {
        double vxi = s.vx[i] + halfDt * s.fx[i];
        double vyi = s.vy[i] + halfDt * s.fy[i];
        double vzi = s.vz[i] + halfDt * s.fz[i];
        s.vx[i] = vxi;
        s.vy[i] = vyi;
        s.vz[i] = vzi;

        double xi = s.x[i] + dt * vxi;
        double yi = s.y[i] + dt * vyi;
        double zi = s.z[i] + dt * vzi;
        xi -= s.Lx * std::floor(xi * invLx);
        yi -= s.Ly * std::floor(yi * invLy);
        zi -= s.Lz * std::floor(zi * invLz);
        s.x[i] = xi;
        s.y[i] = yi;
        s.z[i] = zi;
    }
}

void secondHalfKick(System& s) {
    const double halfDt = 0.5 * s.p.dt;
    for (std::size_t i = 0; i < s.N; ++i) {
        s.vx[i] += halfDt * s.fx[i];
        s.vy[i] += halfDt * s.fy[i];
        s.vz[i] += halfDt * s.fz[i];
    }
}

} // namespace

System initializeSystem(const Params& p) {
    if (p.density <= 0.0) {
        throw std::runtime_error("la densité doit être strictement positive");
    }
    if (p.nx <= 0 || p.ny <= 0 || p.nz <= 0) {
        throw std::runtime_error("nx, ny et nz doivent être strictement positifs");
    }

    System s;
    s.p = p;

    // Maille cubique à faces centrées : 4 atomes par maille conventionnelle.
    // Densité rho = 4/a^3 d'où a = (4/rho)^(1/3).
    s.latticeConstant = std::cbrt(4.0 / p.density);
    s.Lx = p.nx * s.latticeConstant;
    s.Ly = p.ny * s.latticeConstant;
    s.Lz = p.nz * s.latticeConstant;
    s.volume = s.Lx * s.Ly * s.Lz;

    const std::size_t N = 4ULL * static_cast<std::size_t>(p.nx) *
                          static_cast<std::size_t>(p.ny) *
                          static_cast<std::size_t>(p.nz);
    s.N = N;
    s.x.resize(N);
    s.y.resize(N);
    s.z.resize(N);
    s.vx.resize(N);
    s.vy.resize(N);
    s.vz.resize(N);
    s.fx.resize(N);
    s.fy.resize(N);
    s.fz.resize(N);

    static const double basis[4][3] = {
        {0.0, 0.0, 0.0},
        {0.0, 0.5, 0.5},
        {0.5, 0.0, 0.5},
        {0.5, 0.5, 0.0},
    };

    std::size_t atom = 0;
    for (int ix = 0; ix < p.nx; ++ix) {
        for (int iy = 0; iy < p.ny; ++iy) {
            for (int iz = 0; iz < p.nz; ++iz) {
                for (int b = 0; b < 4; ++b) {
                    s.x[atom] = (static_cast<double>(ix) + basis[b][0]) *
                                s.latticeConstant;
                    s.y[atom] = (static_cast<double>(iy) + basis[b][1]) *
                                s.latticeConstant;
                    s.z[atom] = (static_cast<double>(iz) + basis[b][2]) *
                                s.latticeConstant;
                    ++atom;
                }
            }
        }
    }

    // Vitesses initiales déterministes : gaussiennes, centre de masse nul,
    // puis remise à l'échelle pour obtenir exactement la température demandée.
    std::mt19937_64 rng(123456789ULL);
    std::normal_distribution<double> gaussian(0.0, 1.0);

    double sx = 0.0;
    double sy = 0.0;
    double sz = 0.0;
    for (std::size_t i = 0; i < N; ++i) {
        s.vx[i] = gaussian(rng);
        s.vy[i] = gaussian(rng);
        s.vz[i] = gaussian(rng);
        sx += s.vx[i];
        sy += s.vy[i];
        sz += s.vz[i];
    }
    sx /= static_cast<double>(N);
    sy /= static_cast<double>(N);
    sz /= static_cast<double>(N);
    for (std::size_t i = 0; i < N; ++i) {
        s.vx[i] -= sx;
        s.vy[i] -= sy;
        s.vz[i] -= sz;
    }

    if (p.temperature > 0.0) {
        double sumV2 = 0.0;
        for (std::size_t i = 0; i < N; ++i) {
            sumV2 += s.vx[i] * s.vx[i] + s.vy[i] * s.vy[i] + s.vz[i] * s.vz[i];
        }
        // Le centre de masse est fixé : il reste 3(N-1) degrés de liberté.
        const double scale = std::sqrt(
            3.0 * static_cast<double>(N - 1) * p.temperature / sumV2);
        for (std::size_t i = 0; i < N; ++i) {
            s.vx[i] *= scale;
            s.vy[i] *= scale;
            s.vz[i] *= scale;
        }
    }

    // Cellules de taille >= rcut + skin. Il faut au moins 3 cellules par
    // direction pour que le voisinage 3x3x3 couvre le rayon de recherche.
    const double rlist = p.cutoff + p.skin;
    if (rlist <= 0.0) {
        throw std::runtime_error("rcut + skin doit être strictement positif");
    }
    const int ncx = static_cast<int>(std::floor(s.Lx / rlist));
    const int ncy = static_cast<int>(std::floor(s.Ly / rlist));
    const int ncz = static_cast<int>(std::floor(s.Lz / rlist));
    if (ncx >= 3 && ncy >= 3 && ncz >= 3) {
        s.useCells = true;
        s.ncx = ncx;
        s.ncy = ncy;
        s.ncz = ncz;
        s.cellHead.assign(static_cast<std::size_t>(ncx) * ncy * ncz, -1);
        s.cellNext.resize(N);
    }

    return s;
}

void buildNeighborList(System& s) {
    const double rlist = s.p.cutoff + s.p.skin;
    const double rlist2 = rlist * rlist;
    if (s.useCells) {
        buildNeighborListCells(s, rlist2);
    } else {
        buildNeighborListBruteForce(s, rlist2);
    }
}

void computeForces(System& s, double& potentialEnergy, double& virial) {
    std::fill(s.fx.begin(), s.fx.end(), 0.0);
    std::fill(s.fy.begin(), s.fy.end(), 0.0);
    std::fill(s.fz.begin(), s.fz.end(), 0.0);

    const double halfLx = 0.5 * s.Lx;
    const double halfLy = 0.5 * s.Ly;
    const double halfLz = 0.5 * s.Lz;
    const double rc2 = s.p.cutoff * s.p.cutoff;
    const double epsilon = s.p.epsilon;
    const double sigma2 = s.p.sigma * s.p.sigma;

    double energy = 0.0;
    double vir = 0.0;

    for (std::size_t i = 0; i < s.N; ++i) {
        const double xi = s.x[i];
        const double yi = s.y[i];
        const double zi = s.z[i];

        double fxi = s.fx[i];
        double fyi = s.fy[i];
        double fzi = s.fz[i];

        const std::size_t begin = s.neighborStart[i];
        const std::size_t end = s.neighborStart[i + 1];
        for (std::size_t k = begin; k < end; ++k) {
            const int j = s.neighbors[k];
            double dx = minimumImage(s.x[j] - xi, s.Lx, halfLx);
            double dy = minimumImage(s.y[j] - yi, s.Ly, halfLy);
            double dz = minimumImage(s.z[j] - zi, s.Lz, halfLz);
            const double r2 = dx * dx + dy * dy + dz * dz;

            if (r2 < rc2 && r2 > 0.0) {
                const double ir2 = 1.0 / r2;
                const double s2 = sigma2 * ir2;
                const double s6 = s2 * s2 * s2;
                const double s12 = s6 * s6;
                const double common = 2.0 * s12 - s6;

                // Potentiel de Lennard-Jones non décalé.
                energy += 4.0 * epsilon * (s12 - s6);

                // Force sur j : 24 eps (2 (sigma/r)^12 - (sigma/r)^6) r_ij/r^2.
                const double fscalar = 24.0 * epsilon * common * ir2;
                const double fxij = fscalar * dx;
                const double fyij = fscalar * dy;
                const double fzij = fscalar * dz;

                fxi -= fxij;
                fyi -= fyij;
                fzi -= fzij;
                s.fx[j] += fxij;
                s.fy[j] += fyij;
                s.fz[j] += fzij;

                // Viriel de la paire : f_ij . (r_i - r_j).
                vir += 24.0 * epsilon * common;
            }
        }

        s.fx[i] = fxi;
        s.fy[i] = fyi;
        s.fz[i] = fzi;
    }

    potentialEnergy = energy;
    virial = vir;
}

void runSimulation(System& s) {
    const Clock::time_point start = Clock::now();

    // Pas 0 : construction des listes puis calcul des forces.
    Clock::time_point t0 = Clock::now();
    buildNeighborList(s);
    s.tNeighbor += std::chrono::duration<double>(Clock::now() - t0).count();

    double potentialEnergy = 0.0;
    double virial = 0.0;
    t0 = Clock::now();
    computeForces(s, potentialEnergy, virial);
    s.tForce += std::chrono::duration<double>(Clock::now() - t0).count();

    std::printf("# Timestep T U P Time\n");

    const int nsteps = s.p.nsteps;
    const int thermoEvery = s.p.thermoEvery;
    const int neighborEvery = s.p.neighborEvery;

    for (int step = 0; step <= nsteps; ++step) {
        const bool printNow =
            (step == 0) || (step == nsteps) ||
            (thermoEvery > 0 && step % thermoEvery == 0);

        if (printNow) {
            const double kinetic = kineticEnergySum(s);
            const double temperature =
                kinetic / (3.0 * static_cast<double>(s.N - 1));
            const double potentialPerAtom =
                potentialEnergy / static_cast<double>(s.N);
            const double pressure =
                (kinetic + virial) / (3.0 * s.volume);
            const double elapsed = (step == 0) ? 0.0 : secondsSince(start);
            std::printf("%i %e %e %e %6.3lf\n", step, temperature,
                        potentialPerAtom, pressure, elapsed);
        }

        if (step == nsteps) {
            break;
        }

        // Intégration velocity-Verlet : demi-pas de vitesse, déplacement,
        // recalcul des forces au pas suivant, puis demi-pas de vitesse.
        firstHalfKickAndDrift(s);

        if ((step + 1) % neighborEvery == 0) {
            t0 = Clock::now();
            buildNeighborList(s);
            s.tNeighbor +=
                std::chrono::duration<double>(Clock::now() - t0).count();
        }

        t0 = Clock::now();
        computeForces(s, potentialEnergy, virial);
        s.tForce += std::chrono::duration<double>(Clock::now() - t0).count();

        secondHalfKick(s);
    }

    const double tTotal = secondsSince(start);
    const double tOther = tTotal - s.tForce - s.tNeighbor;
    const double performance =
        (tTotal > 0.0)
            ? static_cast<double>(s.N) * static_cast<double>(nsteps) / tTotal
            : 0.0;

    std::printf("# Performance Summary:\n");
    std::printf("# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh "
                "t_comm t_other performance perf/thread grep_string t_extra\n");
    std::printf("1 1 %d %zu %.6e %.6e %.6e %.6e %.6e %.6e %.6e "
                "PERF_SUMMARY 0\n",
                nsteps, s.N, tTotal, s.tForce, s.tNeighbor, 0.0, tOther,
                performance, performance);
}
