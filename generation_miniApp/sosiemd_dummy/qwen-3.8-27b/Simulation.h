// Simulation.h — Lennard-Jones molecular dynamics (single thread, C++17)
#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Parsed input parameters (input file + command-line overrides).
struct Params {
    std::string units      = "lj";
    std::string datafile   = "none";
    std::string forcestyle = "lj";
    double epsilon = 1.0;
    double sigma   = 1.0;
    int    nx = 32, ny = 32, nz = 32;
    int    nsteps = 20;
    double dt = 0.005;
    double T0 = 1.44;
    double density = 0.8442;
    int    K = 20;      // rebuild neighbor list every K steps
    double rc = 2.5;    // force cutoff
    double skin = 0.30; // neighbor-list skin
    int    A = 100;     // print every A steps (0 = step 0 and last only)
};

// One atom: position/velocity/force stored as AoS for cache locality of the
// neighbor access in the force loop.
struct Particle {
    double x, y, z;
};

class Simulation {
public:
    explicit Simulation(const Params& p);

    // Build the FCC lattice (4 atoms per cubic cell) and the initial
    // velocities (Maxwell-Boltzmann, COM removed, scaled so T == T0 exactly).
    void initialize();

    // Rebuild the cell decomposition and the neighbor list (within rc+skin).
    void buildNeighborList();

    // Compute LJ forces for r < rc; also accumulate U (potential energy) and
    // W (virial). Accumulates its wall time into t_force.
    void computeForces();

    // Velocity-Verlet: half kick (v += F*dt/2).
    void kickHalf();
    // Velocity-Verlet: drift (x += v*dt) with periodic wrapping.
    void drift();

    // Observables.
    double temperature() const;  // sum|v_i|^2 / (3N)   (m = kB = 1)
    double energyPerAtom() const; // U / N
    double pressure() const;      // rho*T + W/(3V)
    int    natoms() const { return N; }

    // Accumulated wall times (seconds) of the hot sections.
    double tForce() const { return t_force; }
    double tNeigh() const { return t_neigh; }

private:
    Params p;
    int    N = 0;
    double a = 0.0;   // lattice constant = (4/rho)^(1/3)
    double Lx = 0.0, Ly = 0.0, Lz = 0.0;
    double rc2 = 0.0, rcSkin2 = 0.0;

    std::vector<Particle> pos, vel, force;

    // Neighbor list in CSR form: neighbors of atom i are
    // neighIdx[neighOffset[i] .. neighOffset[i+1]).
    std::vector<int> neighOffset; // size N+1
    std::vector<int> neighIdx;

    // Cell decomposition (CSR): atoms of cell c are
    // cellAtom[cellOffset[c] .. cellOffset[c+1]).
    // Cells tile each box dimension exactly; cell size >= rc+skin so that the
    // 27-cell search finds every pair within rc+skin (periodic seam aligned).
    int    ncx = 0, ncy = 0, ncz = 0;
    double cellSizeX = 0.0, cellSizeY = 0.0, cellSizeZ = 0.0;
    std::vector<int> cellOffset; // size ncells+1
    std::vector<int> cellAtom;   // size N

    double Utotal = 0.0; // total potential energy
    double Wtotal = 0.0; // total virial

    double t_force = 0.0;
    double t_neigh = 0.0;

    unsigned long long rngSeed = 123456789ull;
};
