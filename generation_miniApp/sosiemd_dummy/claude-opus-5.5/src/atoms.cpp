#include "atoms.hpp"

#include <cmath>
#include <random>

namespace {

// Loi normale centrée réduite par Box-Muller sur std::mt19937_64, dont la suite est
// fixée par la norme C++ (contrairement à std::normal_distribution) : mêmes tirages
// d'une exécution et d'une bibliothèque standard à l'autre.
class GaussianRng {
 public:
  explicit GaussianRng(std::uint64_t seed) : engine_(seed) {}

  double operator()() {
    if (has_spare_) {
      has_spare_ = false;
      return spare_;
    }
    const double radius = std::sqrt(-2.0 * std::log(uniform()));
    const double angle = 2.0 * kPi * uniform();
    spare_ = radius * std::sin(angle);
    has_spare_ = true;
    return radius * std::cos(angle);
  }

 private:
  // Uniforme dans ]0, 1] avec 53 bits aléatoires (jamais 0 : log est défini).
  double uniform() { return static_cast<double>((engine_() >> 11) + 1) * 0x1.0p-53; }

  std::mt19937_64 engine_;
  double spare_ = 0.0;
  bool has_spare_ = false;
};

}  // namespace

double lattice_constant(double density) { return std::cbrt(4.0 / density); }

Box make_box(const Params& p) {
  const double a = lattice_constant(p.density);
  return Box{{p.nx * a, p.ny * a, p.nz * a}};
}

void create_fcc_lattice(const Params& p, Atoms& atoms) {
  const double a = lattice_constant(p.density);
  // Positions des 4 atomes de la maille, en unités de a.
  const double basis[4][3] = {{0.0, 0.0, 0.0}, {0.5, 0.5, 0.0}, {0.5, 0.0, 0.5}, {0.0, 0.5, 0.5}};

  atoms.nlocal = static_cast<int>(p.natoms());
  atoms.x.clear();
  atoms.x.reserve(atoms.nlocal);
  for (int k = 0; k < p.nz; ++k)
    for (int j = 0; j < p.ny; ++j)
      for (int i = 0; i < p.nx; ++i)
        for (const auto& b : basis)
          atoms.x.push_back({(i + b[0]) * a, (j + b[1]) * a, (k + b[2]) * a});

  atoms.v.assign(atoms.nlocal, Vec3{});
  atoms.f.assign(atoms.nlocal, Vec3{});
}

void init_velocities(double temperature, std::uint64_t seed, Atoms& atoms) {
  const int n = atoms.nlocal;
  GaussianRng gaussian(seed);
  Vec3 momentum{};
  for (int i = 0; i < n; ++i)
    for (int d = 0; d < 3; ++d) {
      atoms.v[i][d] = gaussian();
      momentum[d] += atoms.v[i][d];
    }

  for (int i = 0; i < n; ++i)
    for (int d = 0; d < 3; ++d) atoms.v[i][d] -= momentum[d] / n;

  const double current = sum_mv2(atoms) / degrees_of_freedom(n);
  const double scale = current > 0.0 ? std::sqrt(temperature / current) : 0.0;
  for (int i = 0; i < n; ++i)
    for (int d = 0; d < 3; ++d) atoms.v[i][d] *= scale;
}

double sum_mv2(const Atoms& atoms) {
  double sum = 0.0;
  for (int i = 0; i < atoms.nlocal; ++i) {
    const Vec3& v = atoms.v[i];
    sum += v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
  }
  return sum;
}
