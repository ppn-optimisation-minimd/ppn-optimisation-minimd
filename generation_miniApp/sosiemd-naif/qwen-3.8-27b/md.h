// md.h — Simulation Lennard-Jones (boîte périodique, 1 thread, double précision).
#pragma once

#include <stdexcept>
#include <string>
#include <vector>

class Simulation {
public:
    // Paramètres physiques et numériques, lus dans le fichier d'entrée puis
    // éventuellement remplacés par la ligne de commande.
    struct Params {
        double epsilon = 0.0;
        double sigma = 0.0;
        int nx = 0, ny = 0, nz = 0;
        int nsteps = 0;
        double dt = 0.0;
        double T0 = 0.0;
        double rho = 0.0;
        int K = 0;       // reconstruction de la liste de voisins tous les K pas
        double rc = 0.0; // rayon de coupure
        double rs = 0.0; // épaisseur de peau
        int A = 0;       // affichage tous les A pas (0 : pas 0 et dernier uniquement)
    };

    // Un atome : position, vitesse et force (masse 1).
    struct Atom {
        double x, y, z;
        double vx, vy, vz;
        double fx, fy, fz;
    };

    // Crée une simulation à partir de paramètres validés par l'appelant.
    static Simulation make(Params p);

    // Initialise puis exécute la simulation ; écrit les résultats sur stdout.
    void run();

    int natoms() const { return N; }
    const Params& params() const { return p; }

private:
    Simulation() = default;

    void init_positions();
    void init_velocities();
    void wrap_positions();
    void build_neighbor_list();
    void compute_forces(double& U_total, double& W_total);
    double temperature() const;

    // Une paire de la liste de voisins : atome i et son image (j + o*L).
    struct Pair {
        int i;
        int j;
        signed char ox, oy, oz; // décalage d'image périodique (-1, 0 ou 1)
    };

    Params p;
    int N = 0;
    double a = 0.0;           // paramètre du réseau FCC
    double Lx = 0.0, Ly = 0.0, Lz = 0.0;
    double volume = 0.0;

    std::vector<Atom> atoms;

    // Liste de voisins (paires non ordonnées, une seule image par paire).
    std::vector<Pair> pairs;

    // Grille de cellules (taille rc+rs), construite une seule fois.
    int ncx = 0, ncy = 0, ncz = 0;
    double cellx = 0.0, celly = 0.0, cellz = 0.0;
    // Pour chaque cellule, les indices de cellules voisines (replées, dédupliqués).
    // La grille ne sert qu'à trouver des candidats ; l'image périodique retenue
    // est calculée à partir des positions au moment de la construction.
    std::vector<int> cell_neigh;   // au plus 27 entrées par cellule
    std::vector<int> cell_neigh_count;
    std::vector<int> atom_cell;   // cellule de chaque atome (mise à jour à chaque construction)
    std::vector<int> cell_start;  // délimitation de chaque cellule dans cell_atoms
    std::vector<int> cell_atoms;  // indices des atomes, triés par cellule
};
