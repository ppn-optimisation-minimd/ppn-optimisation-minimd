// Potentiel de Lennard-Jones coupé à cutforce (sans décalage) : forces, énergie, viriel.
#pragma once
#include "neighbor.hpp"

class LennardJones {
 public:
  explicit LennardJones(const Params& p);

  // Forces sur les atomes et leurs images (troisième loi de Newton sur chaque paire).
  // Si energy_virial : energy = somme sur les paires de 4 eps ((s/r)^12 - (s/r)^6)
  // et virial = somme sur les paires de r.F.
  void compute(System& s, const Neighbor& nb, bool energy_virial);

  double energy = 0, virial = 0;

 private:
  double epsilon, sigma6, cutforcesq;
};
