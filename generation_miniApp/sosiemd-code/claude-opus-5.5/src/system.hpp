// Atomes dans une boîte périodique : création, repliement, images périodiques.
#pragma once
#include <array>
#include <vector>

#include "params.hpp"

using Vec3 = std::array<double, 3>;

// Les atomes réels occupent les indices [0, nlocal) ; à leur suite, [nlocal, x.size())
// sont les images périodiques (« ghosts ») des atomes proches des faces de la boîte.
// Grâce à elles, la recherche de voisins et les forces ignorent la périodicité.
struct System {
  Vec3 box{};                     // la boîte est [0, box[0]) x [0, box[1]) x [0, box[2])
  int nlocal = 0;                 // nombre d'atomes réels
  std::vector<Vec3> x, f;         // positions et forces : atomes réels puis images
  std::vector<Vec3> v;            // vitesses des atomes réels
  std::vector<int> image_src;     // l'image g (indice nlocal + g) copie l'atome image_src[g]
  std::vector<Vec3> image_shift;  // ... décalé de image_shift[g] (± une longueur de boîte)

  // Velocity Verlet (masse 1), le calcul des forces s'intercalant entre les deux moitiés.
  void first_half_step(double dt);     // v += f dt/2 ; x += v dt
  void second_half_step(double dt);    // v += f dt/2

  void wrap();                         // ramène les atomes réels dans la boîte
  void build_images(double cutneigh);  // images de tout atome à moins de cutneigh d'une face
  void update_images();                // recopie la position de chaque atome dans ses images
  void fold_image_forces();            // ajoute la force de chaque image à son atome
};

// Réseau cubique à faces centrées et vitesses initiales, identiques à celles de miniMD.
System create_system(const Params& p);

// Température : somme des m v² / (3N - 3), masse 1.
double temperature(const System& s);
