// Liste de voisins par cases (bins), en demi-liste : chaque paire n'y figure qu'une fois.
#pragma once
#include <array>
#include <cstddef>
#include <vector>

#include "system.hpp"

class Neighbor {
 public:
  Neighbor(const Params& p, const Vec3& box);

  // Range les atomes réels case par case (localité mémoire). Les images sont à refaire.
  void sort_atoms(System& s);

  // Liste des paires (atome réel i, atome ou image j) distantes d'au plus cutneigh.
  void build(const System& s);

  std::vector<std::size_t> first;  // voisins de i : list[first[i]] ... list[first[i + 1] - 1]
  std::vector<int> list;

 private:
  int bin_of(const Vec3& r) const;
  void bin_atoms(const std::vector<Vec3>& x, int n);

  double cutneighsq;
  Vec3 box, inv_size;                // dimensions de la boîte, inverses des côtés de case
  std::array<int, 3> nbin, lo, dim;  // cases dans la boîte, 1er indice de la grille, taille
  std::vector<int> stencil;          // décalages vers les cases voisines (demi-espace)
  std::vector<int> atom_bin;         // case de chaque atome
  std::vector<int> bin_start;        // atomes de la case b : binned[bin_start[b] .. bin_start[b+1])
  std::vector<int> binned;
};
