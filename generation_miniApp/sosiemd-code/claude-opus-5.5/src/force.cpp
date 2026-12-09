#include "force.hpp"

#include <algorithm>

LennardJones::LennardJones(const Params& p)
    : epsilon(p.epsilon),
      sigma6(p.sigma * p.sigma * p.sigma * p.sigma * p.sigma * p.sigma),
      cutforcesq(p.cutforce * p.cutforce) {}

void LennardJones::compute(System& s, const Neighbor& nb, bool energy_virial) {
  const Vec3* x = s.x.data();
  Vec3* f = s.f.data();
  const std::size_t* first = nb.first.data();
  const int* list = nb.list.data();
  std::fill(s.f.begin(), s.f.end(), Vec3{});
  double e = 0, w = 0;

  for (int i = 0; i < s.nlocal; ++i) {
    const Vec3 ri = x[i];
    Vec3 fi{};
    for (std::size_t k = first[i]; k < first[i + 1]; ++k) {
      const int j = list[k];
      const double dx = ri[0] - x[j][0], dy = ri[1] - x[j][1], dz = ri[2] - x[j][2];
      const double rsq = dx * dx + dy * dy + dz * dz;
      if (rsq < cutforcesq) {
        const double sr2 = 1.0 / rsq;
        const double sr6 = sr2 * sr2 * sr2 * sigma6;
        const double fpair = 48.0 * sr6 * (sr6 - 0.5) * sr2 * epsilon;  // |F| / r
        fi[0] += dx * fpair;
        fi[1] += dy * fpair;
        fi[2] += dz * fpair;
        f[j][0] -= dx * fpair;
        f[j][1] -= dy * fpair;
        f[j][2] -= dz * fpair;
        if (energy_virial) {
          e += 4.0 * sr6 * (sr6 - 1.0) * epsilon;
          w += rsq * fpair;
        }
      }
    }
    f[i][0] += fi[0];
    f[i][1] += fi[1];
    f[i][2] += fi[2];
  }
  energy = e;
  virial = w;
}
