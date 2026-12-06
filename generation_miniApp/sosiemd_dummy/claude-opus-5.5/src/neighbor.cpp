#include "neighbor.hpp"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace {

// Test sur les bits (exposant non saturé) : -Ofast (-ffinite-math-only) peut supprimer
// std::isfinite.
bool is_finite(double v) {
  std::uint64_t bits;
  std::memcpy(&bits, &v, sizeof bits);
  return (bits & 0x7FF0000000000000ULL) != 0x7FF0000000000000ULL;
}

// Division entière arrondie vers -infini (b > 0).
int floor_div(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

// v[k] <- v[order[k]] ; le vecteur prend la taille de order (les fantômes disparaissent).
void permute(std::vector<Vec3>& v, const std::vector<int>& order) {
  std::vector<Vec3> sorted(order.size());
  for (std::size_t k = 0; k < order.size(); ++k) sorted[k] = v[order[k]];
  v.swap(sorted);
}

}  // namespace

NeighborList::NeighborList(const Box& box, double cutneigh)
    : box_(box), cutneigh2_(cutneigh * cutneigh) {
  Vec3 binsize{};
  long long nbins = 1;
  for (int d = 0; d < 3; ++d) {
    ninner_[d] = std::max(1, static_cast<int>(box.length[d] / (0.5 * cutneigh)));
    binsize[d] = box.length[d] / ninner_[d];
    inv_binsize_[d] = 1.0 / binsize[d];
    nhalo_[d] = static_cast<int>(std::ceil(cutneigh / binsize[d]));
    nall_[d] = ninner_[d] + 2 * nhalo_[d];
    nbins *= nall_[d];
  }
  if (nbins > INT_MAX) throw std::runtime_error("grille de cases trop grande");
  bin_begin_.assign(nbins, 0);
  bin_end_.assign(nbins, 0);

  // Classement des cases de la grille étendue : intérieures, ou images d'une case intérieure.
  for (int ez = 0; ez < nall_[2]; ++ez)
    for (int ey = 0; ey < nall_[1]; ++ey)
      for (int ex = 0; ex < nall_[0]; ++ex) {
        const int e[3] = {ex, ey, ez};
        int source[3];
        Vec3 shift{};
        bool inner = true;
        for (int d = 0; d < 3; ++d) {
          const int unwrapped = e[d] - nhalo_[d];  // dans [-nhalo, ninner + nhalo[
          const int image = floor_div(unwrapped, ninner_[d]);
          source[d] = unwrapped - image * ninner_[d] + nhalo_[d];
          shift[d] = image * box.length[d];
          inner = inner && image == 0;
        }
        const int bin = (ez * nall_[1] + ey) * nall_[0] + ex;
        if (inner)
          inner_bins_.push_back(bin);
        else
          halo_bins_.push_back({bin, (source[2] * nall_[1] + source[1]) * nall_[0] + source[0], shift});
      }

  // Demi-gabarit : décalages positifs dans l'ordre (z, y, x), vers des cases dont la distance
  // minimale à la case de départ est inférieure à r_c + peau.
  for (int dz = -nhalo_[2]; dz <= nhalo_[2]; ++dz)
    for (int dy = -nhalo_[1]; dy <= nhalo_[1]; ++dy)
      for (int dx = -nhalo_[0]; dx <= nhalo_[0]; ++dx) {
        const bool forward = dz > 0 || (dz == 0 && (dy > 0 || (dy == 0 && dx > 0)));
        const int offset[3] = {dx, dy, dz};
        double gap2 = 0.0;
        for (int d = 0; d < 3; ++d) {
          const double gap = std::max(0, std::abs(offset[d]) - 1) * binsize[d];
          gap2 += gap * gap;
        }
        if (forward && gap2 < cutneigh2_) stencil_.push_back((dz * nall_[1] + dy) * nall_[0] + dx);
      }
}

int NeighborList::bin_of(const Vec3& x) const {
  int c[3];
  for (int d = 0; d < 3; ++d)  // x[d] >= 0 ; le min protège du cas x[d] == L dû aux arrondis
    c[d] = std::min(static_cast<int>(x[d] * inv_binsize_[d]), ninner_[d] - 1) + nhalo_[d];
  return (c[2] * nall_[1] + c[1]) * nall_[0] + c[0];
}

void NeighborList::build(Atoms& atoms) {
  const int n = atoms.nlocal;

  // 1. Repliement dans [0, L[ et comptage des atomes par case (bin_end_ sert de compteur).
  //    Une position non finie ou hors boîte après repliement signale une simulation instable :
  //    on s'arrête proprement plutôt que d'indexer une case inexistante.
  std::vector<int> atom_bin(n);
  std::fill(bin_end_.begin(), bin_end_.end(), 0);
  for (int i = 0; i < n; ++i) {
    Vec3& x = atoms.x[i];
    for (int d = 0; d < 3; ++d) {
      const double length = box_.length[d];
      x[d] -= length * std::floor(x[d] / length);
      if (!is_finite(x[d]) || x[d] < 0.0 || x[d] > length)
        throw std::runtime_error("position non finie ou hors boîte : simulation instable (pas de temps trop grand ?)");
    }
    atom_bin[i] = bin_of(x);
    ++bin_end_[atom_bin[i]];
  }

  // 2. Tri par dénombrement des atomes réels selon leur case.
  int start = 0;
  for (std::size_t b = 0; b < bin_begin_.size(); ++b) {
    bin_begin_[b] = start;
    start += bin_end_[b];
    bin_end_[b] = bin_begin_[b];  // devient le curseur de remplissage
  }
  std::vector<int> order(n);  // order[nouvel indice] = ancien indice
  for (int i = 0; i < n; ++i) order[bin_end_[atom_bin[i]]++] = i;
  permute(atoms.x, order);
  permute(atoms.v, order);

  // 3. Fantômes : chaque case du halo reçoit une copie de sa case source.
  long long total = n;
  for (const HaloBin& h : halo_bins_) total += bin_end_[h.source] - bin_begin_[h.source];
  if (total > INT_MAX) throw std::runtime_error("trop d'atomes fantômes (boîte trop mince ?)");
  int nall = n;
  for (const HaloBin& h : halo_bins_) {
    bin_begin_[h.bin] = nall;
    nall += bin_end_[h.source] - bin_begin_[h.source];
    bin_end_[h.bin] = nall;
  }
  atoms.x.resize(nall);
  atoms.f.resize(nall);
  update_ghosts(atoms);

  // 4. Listes de voisins (format CSR). La réservation, environ 1,3 fois le nombre attendu
  //    dans un fluide homogène, évite les réallocations ; les pages non utilisées ne
  //    consomment pas de mémoire physique.
  const double expected = n * (2.0 / 3.0) * kPi * (n / box_.volume()) * cutneigh2_ * std::sqrt(cutneigh2_);
  if (neighbors.capacity() < 1.3 * expected) neighbors.reserve(static_cast<std::size_t>(1.3 * expected));
  neighbors.clear();
  offsets.resize(n + 1);
  offsets[0] = 0;

  const Vec3* x = atoms.x.data();
  const double cut2 = cutneigh2_;
  for (const int bin : inner_bins_) {  // ordre croissant : les i se suivent de 0 à n-1
    const int last_in_bin = bin_end_[bin];
    for (int i = bin_begin_[bin]; i < last_in_bin; ++i) {
      const Vec3 xi = x[i];
      auto add_close = [&](int first, int last) {  // candidats j dans [first, last[
        for (int j = first; j < last; ++j) {
          const double dx = xi[0] - x[j][0], dy = xi[1] - x[j][1], dz = xi[2] - x[j][2];
          if (dx * dx + dy * dy + dz * dz < cut2) neighbors.push_back(j);
        }
      };
      add_close(i + 1, last_in_bin);
      for (const int offset : stencil_) add_close(bin_begin_[bin + offset], bin_end_[bin + offset]);
      offsets[i + 1] = neighbors.size();
    }
  }
}

void NeighborList::update_ghosts(Atoms& atoms) const {
  for (const HaloBin& h : halo_bins_) {
    const int src = bin_begin_[h.source], dst = bin_begin_[h.bin];
    const int count = bin_end_[h.bin] - dst;
    for (int k = 0; k < count; ++k)
      for (int d = 0; d < 3; ++d) atoms.x[dst + k][d] = atoms.x[src + k][d] + h.shift[d];
  }
}

void NeighborList::reverse_ghost_forces(Atoms& atoms) const {
  for (const HaloBin& h : halo_bins_) {
    const int src = bin_begin_[h.source], dst = bin_begin_[h.bin];
    const int count = bin_end_[h.bin] - dst;
    for (int k = 0; k < count; ++k)
      for (int d = 0; d < 3; ++d) atoms.f[src + k][d] += atoms.f[dst + k][d];
  }
}
