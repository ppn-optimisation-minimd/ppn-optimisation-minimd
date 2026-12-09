// Paramètres de la simulation : fichier d'entrée (format miniMD) et ligne de commande.
#pragma once
#include <string>

struct Params {
  std::string input = "in.param_analyse";
  double epsilon = 1, sigma = 1;  // paramètres Lennard-Jones
  int nx = 0, ny = 0, nz = 0;     // nombre de mailles FCC dans chaque direction
  int nsteps = 0;                 // nombre de pas
  double dt = 0;                  // pas de temps
  double temperature = 0;         // température initiale
  double density = 0;
  int neigh_every = 0;            // K : pas entre deux reconstructions des voisins
  double cutforce = 0, skin = 0;  // rayon de coupure et épaisseur de peau
  int thermo_every = 0;           // A : pas entre deux affichages (0 : début et fin)

  double cutneigh() const { return cutforce + skin; }
};

// Lit les options puis le fichier d'entrée ; quitte avec un message en cas d'erreur.
Params read_params(int argc, char** argv);

// Affiche « sosieMD : erreur : msg » sur la sortie d'erreur et quitte avec le code 1.
[[noreturn]] void fail(const std::string& msg);
