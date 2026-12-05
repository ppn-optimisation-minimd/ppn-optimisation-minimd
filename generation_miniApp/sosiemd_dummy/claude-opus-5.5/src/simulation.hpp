// Boucle de dynamique moléculaire (Verlet vitesse), affichages et chronométrage.
#pragma once

#include <cstdio>

#include "atoms.hpp"
#include "force.hpp"
#include "neighbor.hpp"
#include "params.hpp"

// Grandeurs instantanées affichées.
struct Thermo {
  double temperature;  // Σ m v² / (3N - 3)
  double potential;    // énergie potentielle par atome
  double pressure;     // (Σ m v² + Σ r_ij . F_ij) / (3 V)
  double conserved;    // énergie totale par atome, potentiel décalé de -phi(r_c) : constante du mouvement
};

class Simulation {
 public:
  // État initial : réseau CFC, vitesses, listes de voisins et forces au pas 0.
  explicit Simulation(const Params& p);

  // Avance de p.nsteps pas ; écrit les affichages, les diagnostics et le bilan sur out.
  void run(std::FILE* out);

 private:
  Thermo thermo() const;           // à appeler juste après un calcul de forces avec sommes
  double order_parameter() const;  // 1 pour le cristal CFC parfait, ~0 pour un liquide

  Params p_;
  Box box_;
  LennardJones lj_;
  Atoms atoms_;
  NeighborList neighbor_;
  PairSums sums_;
};
