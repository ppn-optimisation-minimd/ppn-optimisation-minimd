// Force de Lennard-Jones, sans décalage de l'énergie au rayon de coupure.
#pragma once

#include "neighbor.hpp"
#include "system.hpp"

#include <cmath>

struct LennardJones {
    double epsilon, sigma6, cutoffSquared;

    LennardJones(double eps, double sigma, double cutoff)
        : epsilon(eps), sigma6(std::pow(sigma, 6)), cutoffSquared(cutoff * cutoff) {}
};

// Sommes sur les paires, chacune comptée une fois.
struct PairSums {
    double energy = 0;
    double virial = 0;
};

// Calcule system.f.
void computeForces(System& system, const NeighborList& list, const LennardJones& potential);

// Idem, et renvoie l'énergie potentielle et le viriel.
PairSums computeForcesAndSums(System& system, const NeighborList& list, const LennardJones& potential);
