// Force de Lennard-Jones, sans décalage de l'énergie au rayon de coupure.
#pragma once

#include "neighbor.hpp"
#include "system.hpp"

#include <cmath>

struct LennardJones {
    double epsilon, sigma2, sigma6, cutoffSquared;

    LennardJones(double eps, double sigma, double cutoff)
        : epsilon(eps), sigma2(sigma * sigma), sigma6(std::pow(sigma, 6)), cutoffSquared(cutoff * cutoff) {}
};

// Sommes sur les paires, chacune comptée une fois.
struct PairSums {
    double energy = 0;
    double virial = 0;
};

// Calcule system.f, qui doit être nul à l'entrée : les forces y sont ajoutées
// paire par paire. Renvoie l'énergie potentielle et le viriel. La remise à zéro
// de f est faite par celui qui le lit en dernier (l'intégration dans main.cpp,
// ou computeForcesAndAdvance) ou qui l'écrase (NeighborList::build), pour éviter
// un parcours de plus du tableau.
PairSums computeForcesAndSums(System& system, const NeighborList& list, const LennardJones& potential);

// Pas non affichés : calcule les forces (f nul à l'entrée, comme ci-dessus), et,
// pour chaque atome dès que sa force est complète, termine le pas en cours et
// commence le suivant (Verlet vitesse) :
//   v += dt/2 f ; v += dt/2 f ; x += dt v ; f = 0.
// Ce sont les opérations de la passe d'intégration, faites atome par atome
// pendant que ses données sont dans le cache, au lieu d'une passe de plus sur
// x, v et f (voir force.cpp, interiorPairs). Au retour, f est nul.
void computeForcesAndAdvance(System& system, const NeighborList& list, const LennardJones& potential, double dt);
