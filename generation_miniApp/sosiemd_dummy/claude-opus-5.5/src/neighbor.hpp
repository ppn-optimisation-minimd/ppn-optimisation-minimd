// Images périodiques (fantômes) et listes de voisins « demi » construites par cases.
//
// La boîte est découpée en cases de côté >= (r_c + peau) / 2, entourées d'un halo de cases
// assez épais pour contenir tous les voisins d'un atome réel. À chaque reconstruction :
//   1. les atomes réels sont ramenés dans la boîte et triés par case (tri par dénombrement) ;
//   2. chaque case du halo reçoit une copie translatée de la case intérieure dont elle est
//      l'image périodique : ce sont les fantômes, rangés après les atomes réels ;
//   3. pour chaque atome réel i, on retient les atomes j à moins de r_c + peau dont la case
//      suit celle de i dans l'ordre (z, y, x) de la grille étendue, ou qui partagent sa case
//      avec j > i (« demi-gabarit »).
// Chaque paire physique, y compris à travers les bords périodiques, apparaît ainsi une seule
// fois ; la force d'une paire est appliquée aux deux atomes (3e loi de Newton) et les forces
// reçues par les fantômes sont ensuite renvoyées à leurs atomes réels.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "atoms.hpp"

class NeighborList {
 public:
  NeighborList(const Box& box, double cutneigh);

  // Ramène les atomes dans la boîte, les trie par case (x et v sont permutés),
  // recrée les fantômes et les listes de voisins.
  void build(Atoms& atoms);

  // Recopie les positions des atomes réels dans leurs fantômes (pas sans reconstruction).
  void update_ghosts(Atoms& atoms) const;

  // Ajoute aux atomes réels les forces accumulées sur leurs fantômes.
  void reverse_ghost_forces(Atoms& atoms) const;

  // Voisins de l'atome réel i : neighbors[k] pour offsets[i] <= k < offsets[i + 1].
  std::vector<std::size_t> offsets;
  std::vector<int> neighbors;

 private:
  // Case du halo, image de la case intérieure `source` translatée de `shift`.
  struct HaloBin {
    int bin;
    int source;
    Vec3 shift;
  };

  int bin_of(const Vec3& x) const;

  Box box_;
  double cutneigh2_;
  std::array<int, 3> ninner_{};  // cases intérieures par direction
  std::array<int, 3> nhalo_{};   // épaisseur du halo, en cases
  std::array<int, 3> nall_{};    // cases de la grille étendue : ninner + 2 nhalo
  Vec3 inv_binsize_{};
  std::vector<int> bin_begin_, bin_end_;  // atomes de la case b : [bin_begin_[b], bin_end_[b][
  std::vector<int> inner_bins_;           // cases intérieures, en ordre croissant
  std::vector<HaloBin> halo_bins_;
  std::vector<int> stencil_;              // demi-gabarit : décalages d'indice de case
};
