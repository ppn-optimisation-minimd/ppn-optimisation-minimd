// Demi-liste de voisins : chaque paire y figure une seule fois.
//
// Les paires intérieures (image périodique nulle) sont rangées par atome, au
// format CSR. Les paires qui traversent un bord de la boîte sont bien moins
// nombreuses : elles vont dans une liste à part, avec le décalage périodique
// retenu à la construction.
#pragma once

#include "system.hpp"
#include "vec3.hpp"

#include <cstddef>
#include <vector>

struct ImagePair {
    int i, j;
    int image;  // l'atome j est vu en x[j] + imageShifts[image]
};

struct NeighborList {
    double cutoff;                   // rayon de coupure, peau comprise
    std::vector<std::size_t> first;  // voisins de i : neighbors[first[i]] à neighbors[first[i + 1] - 1]
    std::vector<int> neighbors;
    std::vector<ImagePair> imagePairs;
    std::vector<Vec3> imageShifts;

    explicit NeighborList(double cutoffWithSkin) : cutoff(cutoffWithSkin) {}

    // Ramène les positions dans la boîte, renumérote les atomes par cellule et
    // reconstruit la liste. Le contenu de system.f est perdu.
    void build(System& system);
};
