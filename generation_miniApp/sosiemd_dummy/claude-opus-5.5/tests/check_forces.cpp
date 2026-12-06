// Contrôles indépendants du calcul des forces de sosieMD (lancé par valider.sh).
//
//  1. Somme directe : forces, énergie et viriel comparés à une somme O(N²) sur toutes les
//     paires et toutes les images périodiques (ni cases, ni fantômes, ni liste de voisins),
//     pour des configurations désordonnées, des boîtes non cubiques et très petites
//     (L < r_c : un atome interagit avec ses propres images), epsilon et sigma != 1.
//  2. 3e loi de Newton : la somme des forces est nulle.
//  3. Dérivée : F = -dU/dx par différences finies centrées.
//  4. Liste périmée : après des déplacements < peau/2 sans reconstruction (fantômes mis à
//     jour seulement), les forces sont encore exactes.
//  5. Paires manquées en dynamique avec K et peau du fichier d'entrée (mesure, voir README).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <stdexcept>
#include <vector>

#include "atoms.hpp"
#include "force.hpp"
#include "neighbor.hpp"
#include "params.hpp"

namespace {

int failures = 0;

void report(bool ok, const char* what, double error, double tolerance) {
  std::printf("%-6s %-58s erreur %.2e (tolérance %.0e)\n", ok ? "OK" : "ECHEC", what, error, tolerance);
  if (!ok) ++failures;
}

struct Reference {
  double energy = 0.0, virial = 0.0;
  long long npairs = 0;   // paires à moins de r_c
  long long nlisted = 0;  // paires à moins de r_c + peau : taille attendue de la liste
  std::vector<Vec3> f;
};

// Somme directe sur les paires (i, image n de j), r = x_i - x_j - n L, |r| < r_c ;
// compte aussi les paires à moins de cutneigh = r_c + peau.
Reference direct_sum(const Atoms& atoms, const Box& box, const LennardJones& lj, double cutneigh) {
  const int n = atoms.nlocal;
  Reference ref;
  ref.f.assign(n, Vec3{});
  int m[3];  // images à explorer (+1 : les atomes peuvent sortir un peu de la boîte)
  for (int d = 0; d < 3; ++d) m[d] = static_cast<int>(std::ceil(cutneigh / box.length[d])) + 1;
  const double cut2 = lj.cutoff * lj.cutoff;
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      for (int a = -m[0]; a <= m[0]; ++a)
        for (int b = -m[1]; b <= m[1]; ++b)
          for (int c = -m[2]; c <= m[2]; ++c) {
            if (i == j && a == 0 && b == 0 && c == 0) continue;
            const double image[3] = {a * box.length[0], b * box.length[1], c * box.length[2]};
            double r[3], r2 = 0.0;
            for (int d = 0; d < 3; ++d) {
              r[d] = atoms.x[i][d] - atoms.x[j][d] - image[d];
              r2 += r[d] * r[d];
            }
            const bool counted = i < j || (i == j && (c > 0 || (c == 0 && (b > 0 || (b == 0 && a > 0)))));
            if (r2 < cutneigh * cutneigh && counted) ++ref.nlisted;
            if (r2 >= cut2) continue;
            const double sr6 = std::pow(lj.sigma * lj.sigma / r2, 3);
            const double fpair = 24.0 * lj.epsilon * sr6 * (2.0 * sr6 - 1.0) / r2;
            for (int d = 0; d < 3; ++d) ref.f[i][d] += fpair * r[d];
            ref.energy += 0.5 * lj.phi(r2);  // chaque paire est vue deux fois
            ref.virial += 0.5 * fpair * r2;
            if (counted) ++ref.npairs;
          }
  return ref;
}

double max_force_error(const Atoms& atoms, const Reference& ref, double* largest) {
  double err = 0.0, big = 0.0;
  for (int i = 0; i < atoms.nlocal; ++i)
    for (int d = 0; d < 3; ++d) {
      err = std::max(err, std::abs(atoms.f[i][d] - ref.f[i][d]));
      big = std::max(big, std::abs(ref.f[i][d]));
    }
  *largest = big;
  return err;
}

double relative(double a, double b) { return std::abs(a - b) / std::max(1.0, std::abs(b)); }

// Réseau CFC dont chaque atome est déplacé aléatoirement de +-amplitude * a par composante.
Atoms disordered_lattice(const Params& p, double amplitude, std::mt19937_64& rng) {
  Atoms atoms;
  create_fcc_lattice(p, atoms);
  init_velocities(p.temperature, 1, atoms);
  std::uniform_real_distribution<double> u(-1.0, 1.0);
  const double a = lattice_constant(p.density);
  for (int i = 0; i < atoms.nlocal; ++i)
    for (int d = 0; d < 3; ++d) atoms.x[i][d] += amplitude * a * u(rng);
  return atoms;
}

void check_configuration(const char* name, Params p, std::mt19937_64& rng) {
  std::printf("-- %s : %d x %d x %d mailles, densité %g, epsilon %g, sigma %g, r_c %g, peau %g\n", name, p.nx,
              p.ny, p.nz, p.density, p.epsilon, p.sigma, p.cutoff, p.skin);
  const Box box = make_box(p);
  const LennardJones lj{p.epsilon, p.sigma, p.cutoff};
  Atoms atoms = disordered_lattice(p, 0.08, rng);
  NeighborList list(box, p.cutoff + p.skin);
  list.build(atoms);  // trie les atomes : la référence est calculée après
  PairSums sums = compute_forces(atoms, list, lj, true);
  Reference ref = direct_sum(atoms, box, lj, p.cutoff + p.skin);

  double largest = 0.0;
  const double ferr = max_force_error(atoms, ref, &largest);
  report(ferr <= 1e-10 * largest, "forces = somme directe (erreur relative max)", ferr / largest, 1e-10);
  report(relative(sums.energy, ref.energy) <= 1e-11, "énergie = somme directe", relative(sums.energy, ref.energy),
         1e-11);
  report(relative(sums.virial, ref.virial) <= 1e-11, "viriel = somme directe", relative(sums.virial, ref.virial),
         1e-11);
  report(sums.npairs == ref.npairs, "nombre de paires à moins de r_c = somme directe",
         static_cast<double>(std::abs(sums.npairs - ref.npairs)), 0);
  const long long listed = static_cast<long long>(list.neighbors.size());
  report(listed == ref.nlisted, "liste = toutes les paires à moins de r_c + peau",
         static_cast<double>(std::abs(listed - ref.nlisted)), 0);

  Vec3 total{};
  for (int i = 0; i < atoms.nlocal; ++i)
    for (int d = 0; d < 3; ++d) total[d] += atoms.f[i][d];
  const double net = std::max({std::abs(total[0]), std::abs(total[1]), std::abs(total[2])});
  report(net <= 1e-12 * largest * atoms.nlocal, "somme des forces nulle (relative)", net / largest, 1e-12);

  // Différences finies sur quelques coordonnées (les fantômes suivent sans reconstruction).
  const double h = 1e-5;
  const std::vector<Vec3> forces = atoms.f;  // compute_forces écrase atoms.f
  double fd_err = 0.0;
  for (int i = 0; i < atoms.nlocal; i += std::max(1, atoms.nlocal / 7))
    for (int d = 0; d < 3; ++d) {
      const double x0 = atoms.x[i][d], force = forces[i][d];
      atoms.x[i][d] = x0 + h;
      list.update_ghosts(atoms);
      const double up = compute_forces(atoms, list, lj, true).energy;
      atoms.x[i][d] = x0 - h;
      list.update_ghosts(atoms);
      const double down = compute_forces(atoms, list, lj, true).energy;
      atoms.x[i][d] = x0;
      fd_err = std::max(fd_err, std::abs(-(up - down) / (2 * h) - force) / largest);
    }
  list.update_ghosts(atoms);
  report(fd_err <= 1e-6, "F = -dU/dx (différences finies, relative)", fd_err, 1e-6);

  // Liste périmée : chaque atome bouge de moins de peau/2, sans reconstruction.
  std::uniform_real_distribution<double> u(-1.0, 1.0);
  const double step = 0.999 * p.skin / (2.0 * std::sqrt(3.0));
  for (int i = 0; i < atoms.nlocal; ++i)
    for (int d = 0; d < 3; ++d) atoms.x[i][d] += step * u(rng);
  list.update_ghosts(atoms);
  sums = compute_forces(atoms, list, lj, true);
  ref = direct_sum(atoms, box, lj, p.cutoff + p.skin);
  const double stale_err = max_force_error(atoms, ref, &largest) / largest;
  const bool stale_ok = stale_err <= 1e-10 && relative(sums.energy, ref.energy) <= 1e-11 && sums.npairs == ref.npairs;
  report(stale_ok, "liste périmée (déplacements < peau/2) = somme directe", stale_err, 1e-10);
}

// Dynamique avec les paramètres du fichier ; à chaque pas, compare le nombre de paires en
// interaction vu par la liste courante et par une liste reconstruite sur les mêmes positions.
void measure_missed_pairs(Params p, int nsteps) {
  p.nx = p.ny = p.nz = 8;
  const Box box = make_box(p);
  const LennardJones lj{p.epsilon, p.sigma, p.cutoff};
  Atoms atoms;
  create_fcc_lattice(p, atoms);
  init_velocities(p.temperature, 12345, atoms);
  NeighborList list(box, p.cutoff + p.skin);
  list.build(atoms);
  compute_forces(atoms, list, lj, false);

  long long missed = 0, interacting = 0, worst = 0;
  for (int step = 1; step <= nsteps; ++step) {
    for (int i = 0; i < atoms.nlocal; ++i)
      for (int d = 0; d < 3; ++d) {
        atoms.v[i][d] += 0.5 * p.dt * atoms.f[i][d];
        atoms.x[i][d] += p.dt * atoms.v[i][d];
      }
    if (step % p.neigh_every == 0)
      list.build(atoms);
    else
      list.update_ghosts(atoms);
    const long long seen = compute_forces(atoms, list, lj, true).npairs;

    Atoms copy = atoms;
    NeighborList fresh(box, p.cutoff + p.skin);
    fresh.build(copy);
    const long long all = compute_forces(copy, fresh, lj, true).npairs;
    missed += all - seen;
    worst = std::max(worst, all - seen);
    interacting += all;

    for (int i = 0; i < atoms.nlocal; ++i)
      for (int d = 0; d < 3; ++d) atoms.v[i][d] += 0.5 * p.dt * atoms.f[i][d];
  }
  std::printf("-- paires manquées, %d atomes, %d pas, K %d, peau %g : %lld sur %lld paires-pas (%.2e), "
              "au pire %lld sur un pas\n",
              atoms.nlocal, nsteps, p.neigh_every, p.skin, missed, interacting,
              static_cast<double>(missed) / interacting, worst);
  report(missed >= 0, "aucune paire comptée deux fois", 0.0, 0);
}

}  // namespace

int main(int argc, char** argv) {
  std::setvbuf(stdout, nullptr, _IOLBF, 0);  // résultats visibles même en cas d'arrêt brutal
  try {
    Params base;  // paramètres physiques du fichier d'entrée (mêmes options que sosieMD)
    if (!parse_params(argc, argv, base)) return 0;
    std::mt19937_64 rng(2024);

    // 6x6x6 : cases de 1.44 ~ (r_c + peau)/2 comme en production ; le gabarit complet sert.
    Params p = base;
    p.nx = p.ny = p.nz = 6;
    check_configuration("boîte cubique", p, rng);

    p = base;
    p.nx = 3; p.ny = 5; p.nz = 2;
    p.density = 0.6;
    check_configuration("boîte non cubique, faible densité", p, rng);

    p = base;
    p.nx = 3; p.ny = 3; p.nz = 3;
    p.epsilon = 1.7; p.sigma = 1.1; p.density = 0.7; p.cutoff = 2.8; p.skin = 0.5;
    check_configuration("epsilon, sigma, r_c, peau quelconques", p, rng);

    p = base;
    p.nx = 1; p.ny = 2; p.nz = 1;
    check_configuration("boîte plus petite que r_c (auto-images)", p, rng);

    measure_missed_pairs(base, 400);
  } catch (const std::exception& e) {
    std::printf("ECHEC  arrêt sur erreur : %s\n", e.what());
    ++failures;
  }

  std::printf("%s : %d échec(s)\n", failures ? "ECHEC" : "OK", failures);
  return failures ? 1 : 0;
}
