// Potentiel de Lennard-Jones tronqué et calcul des forces sur liste de voisins.
#pragma once

#include <cmath>

#include "atoms.hpp"
#include "neighbor.hpp"

// phi(r) = 4 eps [(sigma/r)^12 - (sigma/r)^6] pour r < r_c, 0 au-delà (ni décalage,
// ni correction de longue portée).
struct LennardJones {
  double epsilon, sigma, cutoff;

  // Formule non tronquée, pour un carré de distance r2.
  double phi(double r2) const {
    const double sr6 = std::pow(sigma * sigma / r2, 3);
    return 4.0 * epsilon * sr6 * (sr6 - 1.0);
  }
};

// Sommes sur les paires à moins de r_c (remplies seulement si demandées).
struct PairSums {
  double energy = 0.0;   // énergie potentielle totale
  double virial = 0.0;   // somme des r_ij . F_ij
  long long npairs = 0;  // nombre de paires en interaction
};

// Calcule atoms.f pour les atomes réels (les positions des fantômes doivent être à jour).
// Avec with_sums, renvoie aussi énergie, viriel et nombre de paires.
PairSums compute_forces(Atoms& atoms, const NeighborList& list, const LennardJones& lj, bool with_sums);
