#ifndef SOSIEMD_SIMULATION_HPP
#define SOSIEMD_SIMULATION_HPP

#include <cstddef>
#include <string>
#include <vector>

// Paramètres lus dans le fichier d'entrée (unités réduites Lennard-Jones).
struct Params {
    std::string units;
    std::string dataFile;
    std::string forceStyle;

    double epsilon = 1.0;
    double sigma = 1.0;

    int nx = 1;
    int ny = 1;
    int nz = 1;
    int nsteps = 0;

    double dt = 0.005;
    double temperature = 1.0;
    double density = 0.8442;

    int neighborEvery = 20;
    double cutoff = 2.5;
    double skin = 0.3;
    int thermoEvery = 100;
};

// État complet de la simulation. Les coordonnées, vitesses et forces sont
// stockées en tableaux séparés pour garder des accès contigus.
struct System {
    Params p;

    double latticeConstant = 0.0;
    double Lx = 0.0;
    double Ly = 0.0;
    double Lz = 0.0;
    double volume = 0.0;
    std::size_t N = 0;

    std::vector<double> x, y, z;
    std::vector<double> vx, vy, vz;
    std::vector<double> fx, fy, fz;

    // Liste de voisins au format CSR : les voisins de i sont
    // neighbors[neighborStart[i] .. neighborStart[i+1]-1]. Une demi-liste
    // est stockée (uniquement les indices j > i).
    std::vector<int> neighbors;
    std::vector<std::size_t> neighborStart;

    // Maillage de cellules pour construire les listes de voisins.
    std::vector<int> cellHead;
    std::vector<int> cellNext;
    int ncx = 0;
    int ncy = 0;
    int ncz = 0;
    bool useCells = false;

    // Temps cumulés (secondes) des parties mesurées.
    double tForce = 0.0;
    double tNeighbor = 0.0;
};

// Construit le système : positions FCC, vitesses initiales, allocation.
System initializeSystem(const Params& p);

// Reconstruit la liste de voisins (cellules ou force brute).
void buildNeighborList(System& s);

// Calcule les forces, l'énergie potentielle totale et le viriel total.
void computeForces(System& s, double& potentialEnergy, double& virial);

// Boucle principale de simulation et sorties standard.
void runSimulation(System& s);

#endif // SOSIEMD_SIMULATION_HPP
