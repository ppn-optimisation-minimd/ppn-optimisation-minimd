// md.cpp — implémentation de la simulation Lennard-Jones.
#include "md.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numeric>

namespace {

using Clock = std::chrono::steady_clock;

double elapsed(Clock::time_point begin, Clock::time_point end) {
    return std::chrono::duration<double>(end - begin).count();
}

// Générateur pseudo-aléatoire déterministe demandé par la spécification :
// s <- (16807 * s) mod 2147483647, renvoie s / 2147483647.
double draw(long long& s) {
    s = (16807LL * s) % 2147483647LL;
    return static_cast<double>(s) / 2147483647.0;
}

double sum_v2(const std::vector<Simulation::Atom>& atoms) {
    double s = 0.0;
    for (const auto& at : atoms)
        s += at.vx * at.vx + at.vy * at.vy + at.vz * at.vz;
    return s;
}

}  // namespace

Simulation Simulation::make(Params p_in) {
    Simulation sim;
    sim.p = std::move(p_in);
    const Params& p = sim.p;

    auto bad = [](const std::string& m) { throw std::runtime_error(m); };
    if (p.nx < 1 || p.ny < 1 || p.nz < 1)
        bad("nx, ny, nz doivent être >= 1");
    if (p.nsteps < 0)
        bad("le nombre de pas doit être >= 0");
    if (p.dt <= 0.0)
        bad("dt doit être > 0");
    if (p.T0 < 0.0)
        bad("T0 doit être >= 0");
    if (p.rho <= 0.0)
        bad("rho doit être > 0");
    if (p.K < 1)
        bad("K doit être >= 1");
    if (p.rc <= 0.0)
        bad("rc doit être > 0");
    if (p.rs < 0.0)
        bad("rs doit être >= 0");
    if (p.A < 0)
        bad("A doit être >= 0");
    if (p.sigma <= 0.0)
        bad("sigma doit être > 0");
    if (p.epsilon < 0.0)
        bad("epsilon doit être >= 0");

    const long long n_ll = 4LL * p.nx * p.ny * p.nz;
    if (n_ll < 1 || n_ll > 2147483647LL)
        bad("nombre d'atomes invalide (4*nx*ny*nz)");
    sim.N = static_cast<int>(n_ll);

    sim.a = std::pow(4.0 / p.rho, 1.0 / 3.0);  // paramètre du réseau FCC
    sim.Lx = p.nx * sim.a;
    sim.Ly = p.ny * sim.a;
    sim.Lz = p.nz * sim.a;
    sim.volume = sim.Lx * sim.Ly * sim.Lz;

    // Grille de cellules de côté (rc + rs) : une paire à distance <= rc + rs
    // a ses deux atomes dans des cellules adjacentes (côte >= rc + rs).
    const double c = p.rc + p.rs;
    sim.ncx = std::max(1, static_cast<int>(std::floor(sim.Lx / c)));
    sim.ncy = std::max(1, static_cast<int>(std::floor(sim.Ly / c)));
    sim.ncz = std::max(1, static_cast<int>(std::floor(sim.Lz / c)));
    sim.cellx = sim.Lx / sim.ncx;
    sim.celly = sim.Ly / sim.ncy;
    sim.cellz = sim.Lz / sim.ncz;

    const int ncells = sim.ncx * sim.ncy * sim.ncz;
    sim.cell_neigh.assign(static_cast<size_t>(ncells) * 27, 0);
    sim.cell_neigh_count.assign(ncells, 0);
    for (int cz = 0; cz < sim.ncz; ++cz)
        for (int cy = 0; cy < sim.ncy; ++cy)
            for (int cx = 0; cx < sim.ncx; ++cx) {
                const int cidx = cx + sim.ncx * (cy + sim.ncy * cz);
                int* dst = &sim.cell_neigh[static_cast<size_t>(cidx) * 27];
                int t = 0;
                for (int dz = -1; dz <= 1; ++dz)
                    for (int dy = -1; dy <= 1; ++dy)
                        for (int dx = -1; dx <= 1; ++dx) {
                            const int xx = (cx + dx + sim.ncx) % sim.ncx;
                            const int yy = (cy + dy + sim.ncy) % sim.ncy;
                            const int zz = (cz + dz + sim.ncz) % sim.ncz;
                            const int nc = xx + sim.ncx * (yy + sim.ncy * zz);
                            bool dup = false;  // une même cellule peut être touchée 2 fois
                            for (int u = 0; u < t; ++u)
                                if (dst[u] == nc) { dup = true; break; }
                            if (!dup)
                                dst[t++] = nc;
                        }
                sim.cell_neigh_count[cidx] = t;
            }

    sim.atom_cell.resize(sim.N);
    sim.cell_start.assign(static_cast<size_t>(ncells) + 1, 0);
    sim.cell_atoms.resize(sim.N);
    return sim;
}

void Simulation::init_positions() {
    atoms.resize(N);
    const double ha = 0.5 * a;
    int idx = 0;
    for (int k = 0; k < 2 * p.nz; ++k)
        for (int j = 0; j < 2 * p.ny; ++j)
            for (int i = 0; i < 2 * p.nx; ++i) {
                if ((i + j + k) & 1)
                    continue;
                atoms[idx].x = i * ha;
                atoms[idx].y = j * ha;
                atoms[idx].z = k * ha;
                ++idx;
            }
}

void Simulation::init_velocities() {
    const int nx2 = 2 * p.nx, ny2 = 2 * p.ny, nz2 = 2 * p.nz;
    int idx = 0;
    for (int k = 0; k < nz2; ++k)
        for (int j = 0; j < ny2; ++j)
            for (int i = 0; i < nx2; ++i) {
                if ((i + j + k) & 1)
                    continue;
                // État initial du générateur de cet atome.
                long long s =
                    static_cast<long long>(k) * ny2 * nx2 + static_cast<long long>(j) * nx2 + i + 1;
                Atom& at = atoms[idx];
                for (int c = 0; c < 3; ++c) {
                    for (int d = 0; d < 5; ++d)
                        draw(s);  // 5 tirages jetés
                    const double v = draw(s);  // 6e tirage
                    if (c == 0)
                        at.vx = v;
                    else if (c == 1)
                        at.vy = v;
                    else
                        at.vz = v;
                }
                ++idx;
            }

    // Retire la vitesse moyenne (composante par composante).
    double mx = 0.0, my = 0.0, mz = 0.0;
    for (const Atom& at : atoms) {
        mx += at.vx;
        my += at.vy;
        mz += at.vz;
    }
    const double inv_n = 1.0 / N;
    mx *= inv_n;
    my *= inv_n;
    mz *= inv_n;
    double v2 = 0.0;
    for (Atom& at : atoms) {
        at.vx -= mx;
        at.vy -= my;
        at.vz -= mz;
        v2 += at.vx * at.vx + at.vy * at.vy + at.vz * at.vz;
    }

    // Facteur unique pour atteindre T = T0, avec T = somme(v^2) / (3N - 3).
    const double scale = (v2 > 0.0) ? std::sqrt(p.T0 * (3.0 * N - 3.0) / v2) : 0.0;
    for (Atom& at : atoms) {
        at.vx *= scale;
        at.vy *= scale;
        at.vz *= scale;
    }
}

void Simulation::wrap_positions() {
    for (Atom& at : atoms) {
        double t = std::fmod(at.x, Lx);
        if (t < 0.0) t += Lx;
        at.x = t;
        t = std::fmod(at.y, Ly);
        if (t < 0.0) t += Ly;
        at.y = t;
        t = std::fmod(at.z, Lz);
        if (t < 0.0) t += Lz;
        at.z = t;
    }
}

void Simulation::build_neighbor_list() {
    pairs.clear();

    // 1. Répartit les atomes sur la grille (positions supposées dans la boîte).
    for (int k = 0; k < N; ++k) {
        int cx = static_cast<int>(atoms[k].x / cellx);
        int cy = static_cast<int>(atoms[k].y / celly);
        int cz = static_cast<int>(atoms[k].z / cellz);
        if (cx >= ncx) cx = ncx - 1;
        if (cy >= ncy) cy = ncy - 1;
        if (cz >= ncz) cz = ncz - 1;
        atom_cell[k] = cx + ncx * (cy + ncy * cz);
    }
    std::fill(cell_start.begin(), cell_start.end(), 0);
    for (int k = 0; k < N; ++k)
        ++cell_start[atom_cell[k] + 1];
    std::partial_sum(cell_start.begin(), cell_start.end(), cell_start.begin());
    std::vector<int> cursor(cell_start.begin(), cell_start.end() - 1);
    for (int k = 0; k < N; ++k)
        cell_atoms[cursor[atom_cell[k]]++] = k;

    // 2. Pour chaque atome i, la grille fournit des candidats j > i dans les
    //    cellules voisines (candidats sûrs : une paire à distance <= rc + rs se
    //    trouve forcément dans des cellules adjacentes). L'image périodique
    //    retenue est la plus proche (minimum image), calculée ici à partir des
    //    positions ; elle est ensuite figée jusqu'à la reconstruction suivante.
    const double c2 = (p.rc + p.rs) * (p.rc + p.rs);
    pairs.reserve(static_cast<size_t>(N) * 26);
    for (int c = 0; c < ncx * ncy * ncz; ++c) {
        const int* neigh = &cell_neigh[static_cast<size_t>(c) * 27];
        const int nn = cell_neigh_count[c];
        const int b0 = cell_start[c], b1 = cell_start[c + 1];
        for (int b = b0; b < b1; ++b) {
            const Atom& ai = atoms[cell_atoms[b]];
            const int i = cell_atoms[b];
            for (int t = 0; t < nn; ++t) {
                const int nc = neigh[t];
                const int c0 = cell_start[nc], c1 = cell_start[nc + 1];
                for (int b2 = c0; b2 < c1; ++b2) {
                    const int j = cell_atoms[b2];
                    if (j <= i)
                        continue;  // une seule image par paire {i, j}
                    const Atom& aj = atoms[j];
                    // Image périodique la plus proche, figée pour cette paire.
                    // ox ∈ {-1,0,1} : dx_force = x[i] - x[j] - ox*Lx.
                    int ox = 0, oy = 0, oz = 0;
                    double dx = ai.x - aj.x;
                    if (dx > 0.5 * Lx) { dx -= Lx; ox = 1; }
                    else if (dx < -0.5 * Lx) { dx += Lx; ox = -1; }
                    double dy = ai.y - aj.y;
                    if (dy > 0.5 * Ly) { dy -= Ly; oy = 1; }
                    else if (dy < -0.5 * Ly) { dy += Ly; oy = -1; }
                    double dz = ai.z - aj.z;
                    if (dz > 0.5 * Lz) { dz -= Lz; oz = 1; }
                    else if (dz < -0.5 * Lz) { dz += Lz; oz = -1; }
                    const double r2 = dx * dx + dy * dy + dz * dz;
                    if (r2 <= c2) {
                        Pair pr;
                        pr.i = i;
                        pr.j = j;
                        pr.ox = static_cast<signed char>(ox);
                        pr.oy = static_cast<signed char>(oy);
                        pr.oz = static_cast<signed char>(oz);
                        pairs.push_back(pr);
                    }
                }
            }
        }
    }
}

void Simulation::compute_forces(double& U_total, double& W_total) {
    U_total = 0.0;
    W_total = 0.0;
    for (Atom& at : atoms) {
        at.fx = 0.0;
        at.fy = 0.0;
        at.fz = 0.0;
    }

    const double rc2 = p.rc * p.rc;
    const double sig2 = p.sigma * p.sigma;
    const double eps = p.epsilon;
    for (const Pair& pr : pairs) {
        Atom& ai = atoms[pr.i];
        Atom& aj = atoms[pr.j];
        // L'image de j est figée à la construction : x[j] + ox*Lx, etc.
        const double dx = ai.x - aj.x - pr.ox * Lx;
        const double dy = ai.y - aj.y - pr.oy * Ly;
        const double dz = ai.z - aj.z - pr.oz * Lz;
        const double r2 = dx * dx + dy * dy + dz * dz;
        if (r2 >= rc2)
            continue;  // la liste contient les paires jusqu'à rc + rs
        const double inv_r2 = 1.0 / r2;
        double q = sig2 * inv_r2;
        q = q * q * q;  // q = sigma^6 / r^6
        const double fmag = 48.0 * eps * q * (q - 0.5) * inv_r2;  // F = 48 eps q (q - 1/2) / r^2
        U_total += 4.0 * eps * q * (q - 1.0);
        W_total += 48.0 * eps * q * (q - 0.5);  // F * r^2
        const double fdx = fmag * dx, fdy = fmag * dy, fdz = fmag * dz;
        ai.fx += fdx;
        ai.fy += fdy;
        ai.fz += fdz;
        aj.fx -= fdx;
        aj.fy -= fdy;
        aj.fz -= fdz;
    }
}

double Simulation::temperature() const {
    return sum_v2(atoms) / (3.0 * N - 3.0);
}

void Simulation::run() {
    init_positions();
    init_velocities();

    // État initial : liste de voisins puis forces (avant le pas 1).
    double U = 0.0, W = 0.0;
    build_neighbor_list();
    compute_forces(U, W);

    std::printf("# Timestep T U P Time\n");
    {
        const double v2 = sum_v2(atoms);
        const double T = v2 / (3.0 * N - 3.0);
        const double Uper = U / N;
        const double P = (v2 + W) / (3.0 * volume);
        std::printf("%d %e %e %e %6.3f\n", 0, T, Uper, P, 0.0);
    }

    // Boucle de simulation (seule partie chronométrée pour t_total).
    const Clock::time_point t_loop = Clock::now();
    double t_force = 0.0, t_neigh = 0.0;
    const double h = 0.5 * p.dt;
    for (int n = 1; n <= p.nsteps; ++n) {
        // 1. v += (dt/2) f ; x += dt v
        for (Atom& at : atoms) {
            at.vx += h * at.fx;
            at.vy += h * at.fy;
            at.vz += h * at.fz;
            at.x += p.dt * at.vx;
            at.y += p.dt * at.vy;
            at.z += p.dt * at.vz;
        }
        // 2. Si n multiple de K : boîte + reconstruction de la liste.
        if (n % p.K == 0) {
            const Clock::time_point t0 = Clock::now();
            wrap_positions();
            build_neighbor_list();
            t_neigh += elapsed(t0, Clock::now());
        }
        // 3. Forces.
        {
            const Clock::time_point t0 = Clock::now();
            compute_forces(U, W);
            t_force += elapsed(t0, Clock::now());
        }
        // 4. v += (dt/2) f
        for (Atom& at : atoms) {
            at.vx += h * at.fx;
            at.vy += h * at.fy;
            at.vz += h * at.fz;
        }
        // Affichage.
        const bool print = (p.A > 0 && n % p.A == 0) || n == p.nsteps;
        if (print) {
            const double v2 = sum_v2(atoms);
            const double T = v2 / (3.0 * N - 3.0);
            const double Uper = U / N;
            const double P = (v2 + W) / (3.0 * volume);
            std::printf("%d %e %e %e %6.3f\n", n, T, Uper, P, elapsed(t_loop, Clock::now()));
        }
    }
    const double t_total = elapsed(t_loop, Clock::now());
    const double t_comm = 0.0;  // les images périodiques sont gérées dans forces/liste
    const double t_other = t_total - t_force - t_neigh - t_comm;
    const double perf = (t_total > 0.0) ? static_cast<double>(N) * p.nsteps / t_total : 0.0;

    std::printf("\n# Performance Summary:\n");
    std::printf(
        "# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other "
        "performance perf/thread grep_string t_extra\n");
    std::printf("1 1 %d %d %f %f %f %f %f %f %f PERF_SUMMARY %f\n", p.nsteps, N, t_total,
                t_force, t_neigh, t_comm, t_other, perf, perf, 0.0);
}
