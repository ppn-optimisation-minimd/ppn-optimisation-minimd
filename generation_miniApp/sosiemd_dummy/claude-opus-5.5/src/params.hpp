// Paramètres d'une simulation : fichier d'entrée puis options de la ligne de commande.
#pragma once

#include <iosfwd>
#include <string>

// Valeurs par défaut : celles de in.param_analyse (toutes sont relues dans le fichier).
struct Params {
  std::string input_file = "in.param_analyse";
  double epsilon = 1.0;      // profondeur du puits LJ
  double sigma = 1.0;        // diamètre LJ
  int nx = 32, ny = 32, nz = 32;  // mailles CFC dans chaque direction
  int nsteps = 20;           // nombre de pas
  double dt = 0.005;         // pas de temps
  double temperature = 1.44; // température initiale
  double density = 0.8442;   // atomes par unité de volume
  int neigh_every = 20;      // K : listes de voisins reconstruites tous les K pas
  double cutoff = 2.5;       // rayon de coupure du potentiel
  double skin = 0.3;         // peau ajoutée au rayon de coupure pour les listes
  int thermo_every = 100;    // A : affichage tous les A pas (0 : premier et dernier pas)

  long long natoms() const { return 4LL * nx * ny * nz; }
};

void print_usage(std::ostream& out);

// Lit les options, le fichier d'entrée, applique les remplacements et vérifie les valeurs.
// Renvoie false si l'aide a été demandée (rien d'autre à faire).
// Lève std::runtime_error avec un message explicite en cas d'erreur.
bool parse_params(int argc, char** argv, Params& p);
