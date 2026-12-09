#include "system.hpp"

#include <algorithm>
#include <climits>
#include <cmath>

// Générateur de Park et Miller (méthode de Schrage), celui de miniMD.
static double park_miller(int& seed) {
  constexpr int a = 16807, m = 2147483647, q = 127773, r = 2836;  // m = a q + r
  const int k = seed / q;
  seed = a * (seed - k * q) - r * k;
  if (seed < 0) seed += m;
  return seed * (1.0 / m);
}

System create_system(const Params& p) {
  System s;
  const double alat = std::pow(4.0 / p.density, 1.0 / 3.0);  // arête de la maille (4 atomes)
  s.box = {p.nx * alat, p.ny * alat, p.nz * alat};
  s.nlocal = 4 * p.nx * p.ny * p.nz;
  s.x.reserve(s.nlocal);
  s.v.reserve(s.nlocal);

  // Sites (i, j, k) de la grille de pas alat/2 tels que i + j + k soit pair. Chaque site
  // a sa propre graine (son numéro) : les vitesses ne dépendent pas de l'ordre de création.
  for (int k = 0; k < 2 * p.nz; ++k)
    for (int j = 0; j < 2 * p.ny; ++j)
      for (int i = 0; i < 2 * p.nx; ++i) {
        if ((i + j + k) % 2 != 0) continue;
        s.x.push_back({0.5 * alat * i, 0.5 * alat * j, 0.5 * alat * k});
        int seed = (k * 2 * p.ny + j) * 2 * p.nx + i + 1;
        Vec3 vel;
        for (double& c : vel) {  // 6e, 12e et 18e tirages
          for (int skip = 0; skip < 5; ++skip) park_miller(seed);
          c = park_miller(seed);
        }
        s.v.push_back(vel);
      }

  // Quantité de mouvement totale nulle, puis mise à la température demandée.
  Vec3 mean{};
  for (const Vec3& vel : s.v)
    for (int d = 0; d < 3; ++d) mean[d] += vel[d];
  for (double& m : mean) m /= s.nlocal;
  for (Vec3& vel : s.v)
    for (int d = 0; d < 3; ++d) vel[d] -= mean[d];
  const double factor = std::sqrt(p.temperature / temperature(s));
  for (Vec3& vel : s.v)
    for (double& c : vel) c *= factor;

  s.f.assign(s.nlocal, Vec3{});
  return s;
}

double temperature(const System& s) {
  double sum = 0;
  for (int i = 0; i < s.nlocal; ++i) {
    const Vec3& vel = s.v[i];
    sum += vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2];
  }
  return sum * (1.0 / (3.0 * s.nlocal - 3.0));
}

void System::first_half_step(double dt) {
  const double half_dt = 0.5 * dt;
  for (int i = 0; i < nlocal; ++i)
    for (int d = 0; d < 3; ++d) {
      v[i][d] += half_dt * f[i][d];
      x[i][d] += dt * v[i][d];
    }
}

void System::second_half_step(double dt) {
  const double half_dt = 0.5 * dt;
  for (int i = 0; i < nlocal; ++i)
    for (int d = 0; d < 3; ++d) v[i][d] += half_dt * f[i][d];
}

// Entre deux reconstructions, les atomes peuvent sortir de la boîte : on les y ramène
// (une seule correction, comme miniMD ; au-delà, la liste de voisins serait fausse).
void System::wrap() {
  for (int i = 0; i < nlocal; ++i)
    for (int d = 0; d < 3; ++d) {
      double& c = x[i][d];
      if (c < 0.0) c += box[d];
      if (c >= box[d]) c -= box[d];
      if (!(c >= 0.0 && c < box[d]))
        fail("un atome a parcouru plus d'une boîte entre deux reconstructions des voisins "
             "(simulation instable : réduire dt ou K)");
    }
}

// Mêmes images que les échanges de miniMD avec lui-même : dimension par dimension, on
// recopie les atomes (réels et images déjà créées, d'où les arêtes et les coins) situés
// dans la tranche [0, cutneigh] décalés de +L, et ceux de [L - cutneigh, L] décalés de -L.
// Si la boîte est plus étroite que cutneigh, on recommence sur les images de l'étape
// précédente (copies à 2L, 3L...).
void System::build_images(double cutneigh) {
  x.resize(nlocal);
  image_src.clear();
  image_shift.clear();
  auto copy_slab = [&](int first, int last, int d, double lo, double hi, double shift) {
    for (int i = first; i < last; ++i)
      if (x[i][d] >= lo && x[i][d] <= hi) {
        Vec3 r = x[i], s{};
        r[d] += shift;
        s[d] = shift;
        x.push_back(r);
        image_src.push_back(i);
        image_shift.push_back(s);
      }
  };
  for (int d = 0; d < 3; ++d) {
    const double L = box[d];
    const int repeat = static_cast<int>(cutneigh / L + 1);
    for (int n = 0, last = 0; n < repeat; ++n) {
      const int first = last;
      last = static_cast<int>(x.size());
      copy_slab(first, last, d, n * L, std::min(cutneigh, (n + 1) * L), +L);
      copy_slab(first, last, d, std::max(L - cutneigh, -n * L), (1 - n) * L, -L);
    }
  }
  if (x.size() > INT_MAX) fail("trop d'atomes et d'images");
  f.resize(x.size());
}

void System::update_images() {
  for (std::size_t g = 0; g < image_src.size(); ++g)
    for (int d = 0; d < 3; ++d) x[nlocal + g][d] = x[image_src[g]][d] + image_shift[g][d];
}

// En ordre inverse : une image d'image rend d'abord sa force à l'image dont elle est copiée.
void System::fold_image_forces() {
  for (std::size_t g = image_src.size(); g-- > 0;)
    for (int d = 0; d < 3; ++d) f[image_src[g]][d] += f[nlocal + g][d];
}
