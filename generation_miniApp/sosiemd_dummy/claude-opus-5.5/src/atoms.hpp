// Atomes, boîte périodique et état initial (réseau CFC, vitesses aléatoires).
#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "params.hpp"

using Vec3 = std::array<double, 3>;

constexpr double kPi = 3.14159265358979323846;

// Boîte orthorhombique périodique [0, L[ dans chaque direction.
struct Box {
  Vec3 length{};
  double volume() const { return length[0] * length[1] * length[2]; }
};

// Tous les atomes ont la masse 1. Les nlocal premiers éléments de x et f sont les atomes
// réels ; viennent ensuite leurs images périodiques (« fantômes »), gérées par NeighborList.
struct Atoms {
  int nlocal = 0;
  std::vector<Vec3> x;  // positions : réels puis fantômes
  std::vector<Vec3> v;  // vitesses : réels seulement
  std::vector<Vec3> f;  // forces : réels puis fantômes
};

// Arête de la maille cubique CFC (4 atomes par maille) : a = (4 / densité)^(1/3).
double lattice_constant(double density);

Box make_box(const Params& p);

// Place 4 nx ny nz atomes aux nœuds d'un réseau CFC parfait.
void create_fcc_lattice(const Params& p, Atoms& atoms);

// Tire des vitesses gaussiennes reproductibles, annule la quantité de mouvement totale
// et met à l'échelle pour obtenir exactement la température demandée.
void init_velocities(double temperature, std::uint64_t seed, Atoms& atoms);

// Somme de m v² sur les atomes réels (= 2 × énergie cinétique).
double sum_mv2(const Atoms& atoms);

// Degrés de liberté : 3N moins les 3 de la quantité de mouvement totale, fixée à 0
// (N >= 4 : une maille au moins).
inline double degrees_of_freedom(int natoms) { return 3.0 * natoms - 3.0; }
