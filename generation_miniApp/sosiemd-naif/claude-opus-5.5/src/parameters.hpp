// Paramètres de la simulation : fichier d'entrée et ligne de commande.
#pragma once

#include <string>

struct Parameters {
    double epsilon, sigma;   // Lennard-Jones
    int nx, ny, nz;          // mailles dans chaque direction
    int steps;               // nombre de pas
    double dt;               // pas de temps
    double temperature;      // température initiale
    double density;          // atomes par unité de volume
    int rebuildInterval;     // pas entre deux constructions de la liste de voisins
    double cutoff;           // rayon de coupure
    double skin;             // épaisseur de peau
    int printInterval;       // pas entre deux affichages (0 : premier et dernier)
};

// Lit la ligne de commande puis le fichier d'entrée qu'elle désigne.
// Lève std::runtime_error si l'un des deux est invalide.
// Affiche l'aide et renvoie false si -h est présent.
bool readParameters(int argc, char** argv, Parameters& params);
