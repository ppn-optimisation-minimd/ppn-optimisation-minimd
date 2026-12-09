#include "neighbor.hpp"

#include <algorithm>
#include <cmath>

// Grille de miniMD : dans chaque direction, nbin = 5/6 du nombre de mailles (au moins 1)
// cases dans la boîte, la grille débordant de cutneigh (plus une marge) de chaque côté
// pour accueillir les images. Le stencil couvre les cases dont la distance minimale à la
// case centrale est inférieure à cutneigh, dans le demi-espace « au-dessus » (z, puis y,
// puis x) : ainsi chaque paire n'est examinée que depuis un seul de ses deux atomes.
Neighbor::Neighbor(const Params& p, const Vec3& L) : box(L) {
  const double rc = p.cutneigh();
  cutneighsq = rc * rc;
  const int cells[3] = {p.nx, p.ny, p.nz};
  Vec3 size;
  std::array<int, 3> reach;
  for (int d = 0; d < 3; ++d) {
    nbin[d] = std::max(1, static_cast<int>(5.0 / 6.0 * cells[d]));
    size[d] = L[d] / nbin[d];
    inv_size[d] = 1.0 / size[d];
    // Cases de -cutneigh et de L + cutneigh (marge relative 1e-6), plus une case de chaque
    // côté ; le premier -1 complète l'arrondi vers zéro d'un nombre négatif.
    lo[d] = static_cast<int>(-(rc + 1e-6 * L[d]) * inv_size[d]) - 1 - 1;
    const int hi = static_cast<int>((L[d] + rc + 1e-6 * L[d]) * inv_size[d]) + 1;
    dim[d] = hi - lo[d] + 1;
    reach[d] = static_cast<int>(rc * inv_size[d]);  // portée du stencil, en cases
    if (reach[d] * size[d] < 0.999 * rc) ++reach[d];  // (facteur 0.999 de miniMD)
  }
  auto gap = [&](int n, int d) {  // écart minimal entre deux cases distantes de n
    return n > 0 ? (n - 1) * size[d] : n < 0 ? (n + 1) * size[d] : 0.0;
  };
  stencil = {0};
  for (int k = 0; k <= reach[2]; ++k)
    for (int j = -reach[1]; j <= reach[1]; ++j)
      for (int i = -reach[0]; i <= reach[0]; ++i) {
        if (k == 0 && (j < 0 || (j == 0 && i <= 0))) continue;
        const double gx = gap(i, 0), gy = gap(j, 1), gz = gap(k, 2);
        if (gx * gx + gy * gy + gz * gz < cutneighsq) stencil.push_back((k * dim[1] + j) * dim[0] + i);
      }
}

// Case d'une position. Les arrondis sont ceux de miniMD : une image (x ± L) tombe dans
// la case de son atome décalée d'exactement nbin, ce dont dépend l'unicité des paires.
int Neighbor::bin_of(const Vec3& r) const {
  int idx[3];
  for (int d = 0; d < 3; ++d) {
    int c;
    if (r[d] >= box[d])
      c = static_cast<int>((r[d] - box[d]) * inv_size[d]) + nbin[d];
    else if (r[d] >= 0.0)
      c = static_cast<int>(r[d] * inv_size[d]);
    else
      c = static_cast<int>(r[d] * inv_size[d]) - 1;
    idx[d] = c - lo[d];
    if (idx[d] < 0 || idx[d] >= dim[d]) fail("atome hors de la grille de cases (simulation instable ?)");
  }
  return (idx[2] * dim[1] + idx[1]) * dim[0] + idx[0];
}

// Tri par dénombrement des n premiers atomes : binned liste les atomes case par case,
// dans l'ordre croissant des indices à l'intérieur d'une case.
void Neighbor::bin_atoms(const std::vector<Vec3>& x, int n) {
  atom_bin.resize(n);
  bin_start.assign(static_cast<std::size_t>(dim[0]) * dim[1] * dim[2] + 1, 0);
  for (int i = 0; i < n; ++i) {
    atom_bin[i] = bin_of(x[i]);
    ++bin_start[atom_bin[i] + 1];
  }
  for (std::size_t b = 1; b < bin_start.size(); ++b) bin_start[b] += bin_start[b - 1];
  std::vector<int> next(bin_start.begin(), bin_start.end() - 1);
  binned.resize(n);
  for (int i = 0; i < n; ++i) binned[next[atom_bin[i]]++] = i;
}

void Neighbor::sort_atoms(System& s) {
  bin_atoms(s.x, s.nlocal);
  for (std::vector<Vec3>* a : {&s.x, &s.v}) {  // un tableau à la fois : moins de mémoire
    std::vector<Vec3> sorted;
    sorted.reserve(a->size());  // place pour les images qui suivront dans x
    for (int k = 0; k < s.nlocal; ++k) sorted.push_back((*a)[binned[k]]);
    a->swap(sorted);
  }
}

// Dans la case même de i, la paire (i, j) n'est gardée que d'un côté : j > i pour deux
// atomes réels ; pour une image, si elle est « au-dessus » de i (z, puis y, puis x).
static inline bool keep_in_same_bin(int i, int j, int nlocal, const Vec3& ri, const Vec3& rj) {
  if (j < nlocal) return j > i;
  if (rj[2] != ri[2]) return rj[2] > ri[2];
  if (rj[1] != ri[1]) return rj[1] > ri[1];
  return rj[0] >= ri[0];
}

void Neighbor::build(const System& s) {
  const int nlocal = s.nlocal;
  const Vec3* x = s.x.data();
  bin_atoms(s.x, static_cast<int>(s.x.size()));
  first.resize(nlocal + 1);
  list.clear();
  if (list.capacity() == 0) {  // nombre de paires attendu (+20 %) : évite les réallocations
    const double half_sphere = 2.0 / 3.0 * 3.14159265358979 * cutneighsq * std::sqrt(cutneighsq);
    list.reserve(static_cast<std::size_t>(1.2 * nlocal * half_sphere * nlocal / (box[0] * box[1] * box[2])));
  }
  for (int i = 0; i < nlocal; ++i) {
    first[i] = list.size();
    const Vec3 ri = x[i];
    for (const int offset : stencil) {
      const int b = atom_bin[i] + offset;
      for (int k = bin_start[b]; k < bin_start[b + 1]; ++k) {
        const int j = binned[k];
        if (offset == 0 && !keep_in_same_bin(i, j, nlocal, ri, x[j])) continue;
        const double dx = ri[0] - x[j][0], dy = ri[1] - x[j][1], dz = ri[2] - x[j][2];
        if (dx * dx + dy * dy + dz * dz <= cutneighsq) list.push_back(j);
      }
    }
  }
  first[nlocal] = list.size();
}
