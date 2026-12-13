// Demi-liste de voisins : chaque paire y figure une seule fois.
//
// Les paires intérieures (image périodique nulle) sont rangées par atome, au
// format CSR ; la liste de chaque atome est complétée à un multiple de 4 (au
// moins 4) par des places qui désignent l'atome lui-même. Les paires qui
// traversent un bord de la boîte sont bien moins nombreuses : elles vont dans une
// liste à part, avec le décalage périodique retenu à la construction ; cette liste
// est complétée à un multiple de 4 par des paires (0, 0, image nulle), à distance
// nulle, dont la force est ignorée (force.cpp la calcule par groupes de quatre).
//
// Propriété dont dépend computeForcesAndAdvance (force.cpp) : tout voisin j de
// la liste intérieure de l'atome i vérifie j > i (hors places de complément,
// j = i). Les atomes sont rangés par cellule, le demi-voisinage d'une cellule ne
// contient que des cellules d'indice supérieur ou la cellule elle-même (à partir
// de i + 1), et toute paire qui passe par une image périodique va dans
// imagePairs (neighbor.cpp : halfStencil, innerRows et addPairsOfAtom).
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
    std::vector<std::size_t> first;  // voisins de i : neighbors[first[i]] à neighbors[first[i + 1] - 1] (complément compris)
    std::vector<int> neighbors;
    std::vector<ImagePair> imagePairs;
    std::vector<Vec3> imageShifts;

    explicit NeighborList(double cutoffWithSkin) : cutoff(cutoffWithSkin) {}

    // Ramène les positions dans la boîte, renumérote les atomes par cellule et
    // reconstruit la liste. system.f sert d'espace de travail : il est nul au retour.
    void build(System& system);
};
