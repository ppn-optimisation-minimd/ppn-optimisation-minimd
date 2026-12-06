#include "force.hpp"

#include <algorithm>

namespace {

// Boucle sur les paires de la liste demi. Pour une paire à distance r < r_c :
//   F_i = -F_j = 24 eps [2 (sigma/r)^12 - (sigma/r)^6] / r² * (x_i - x_j).
// WithSums est un paramètre de compilation : les pas sans affichage ne paient pas
// le calcul de l'énergie et du viriel.
template <bool WithSums>
PairSums pair_loop(Atoms& atoms, const NeighborList& list, const LennardJones& lj) {
  const double c24 = 24.0 * lj.epsilon, c4 = 4.0 * lj.epsilon;
  const double sigma2 = lj.sigma * lj.sigma, cut2 = lj.cutoff * lj.cutoff;
  const std::vector<Vec3>& x = atoms.x;
  std::vector<Vec3>& f = atoms.f;
  PairSums sums;

  for (int i = 0; i < atoms.nlocal; ++i) {
    const Vec3 xi = x[i];
    Vec3 fi{0.0, 0.0, 0.0};
    for (std::size_t k = list.offsets[i]; k < list.offsets[i + 1]; ++k) {
      const int j = list.neighbors[k];
      const double dx = xi[0] - x[j][0], dy = xi[1] - x[j][1], dz = xi[2] - x[j][2];
      const double r2 = dx * dx + dy * dy + dz * dz;
      if (r2 < cut2) {
        const double inv_r2 = 1.0 / r2;
        const double sr2 = sigma2 * inv_r2;
        const double sr6 = sr2 * sr2 * sr2;
        const double fpair = c24 * sr6 * (2.0 * sr6 - 1.0) * inv_r2;
        fi[0] += fpair * dx;
        fi[1] += fpair * dy;
        fi[2] += fpair * dz;
        f[j][0] -= fpair * dx;
        f[j][1] -= fpair * dy;
        f[j][2] -= fpair * dz;
        if constexpr (WithSums) {
          sums.energy += c4 * sr6 * (sr6 - 1.0);
          sums.virial += fpair * r2;
          ++sums.npairs;
        }
      }
    }
    f[i][0] += fi[0];
    f[i][1] += fi[1];
    f[i][2] += fi[2];
  }
  return sums;
}

}  // namespace

PairSums compute_forces(Atoms& atoms, const NeighborList& list, const LennardJones& lj, bool with_sums) {
  std::fill(atoms.f.begin(), atoms.f.end(), Vec3{0.0, 0.0, 0.0});
  const PairSums sums = with_sums ? pair_loop<true>(atoms, list, lj) : pair_loop<false>(atoms, list, lj);
  list.reverse_ghost_forces(atoms);
  return sums;
}
