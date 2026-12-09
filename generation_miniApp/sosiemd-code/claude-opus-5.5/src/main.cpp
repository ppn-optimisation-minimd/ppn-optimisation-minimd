// sosieMD : même simulation que le cas Lennard-Jones de miniMD (Mantevo),
// sur un seul processus et un seul thread.
#include <chrono>
#include <cstdio>

#include "force.hpp"
#include "neighbor.hpp"
#include "system.hpp"

using Clock = std::chrono::steady_clock;

static double seconds(Clock::duration d) { return std::chrono::duration<double>(d).count(); }

// Chronomètre à tours : lap(t) ajoute à t le temps écoulé depuis le tour précédent.
struct Laps {
  Clock::time_point last = Clock::now();
  void lap(double& t) {
    const Clock::time_point now = Clock::now();
    t += seconds(now - last);
    last = now;
  }
};

int main(int argc, char** argv) {
  const Clock::time_point setup_start = Clock::now();
  const Params p = read_params(argc, argv);
  System s = create_system(p);
  Neighbor neighbor(p, s.box);
  LennardJones lj(p);
  const int natoms = s.nlocal;
  const double dof = 3.0 * natoms - 3.0;                        // degrés de liberté
  const double p_scale = 1.0 / 3 / s.box[0] / s.box[1] / s.box[2];  // P = (dof T + viriel) / 3V

  std::printf("# sosieMD : cas Lennard-Jones de miniMD, 1 processus, 1 thread\n");
  std::printf("# Fichier d'entrée : %s\n", p.input.c_str());
  std::printf("# Atomes : %d ; boîte : %.2f %.2f %.2f (mailles : %d %d %d) ; densité : %f\n", natoms,
              s.box[0], s.box[1], s.box[2], p.nx, p.ny, p.nz, p.density);
  std::printf("# epsilon, sigma : %g %g ; coupure : %f ; peau : %f ; dt : %f ; pas : %d\n", p.epsilon,
              p.sigma, p.cutforce, p.skin, p.dt, p.nsteps);
  std::printf("# Voisins reconstruits tous les %d pas ; affichage tous les %d pas\n", p.neigh_every,
              p.thermo_every);

  double t_force = 0, t_neigh = 0, t_comm = 0, t_other = 0;
  Laps laps;
  // Reconstruction : atomes ramenés dans la boîte et triés par case, images, voisins.
  auto rebuild = [&] {
    s.wrap();
    laps.lap(t_comm);
    neighbor.sort_atoms(s);
    laps.lap(t_neigh);
    s.build_images(p.cutneigh());
    laps.lap(t_comm);
    neighbor.build(s);
    laps.lap(t_neigh);
  };
  auto print_thermo = [&](int step, double time) {
    const double t = temperature(s);
    std::printf("%i %e %e %e %6.3lf\n", step, t, lj.energy / natoms, (t * dof + lj.virial) * p_scale, time);
  };

  rebuild();
  lj.compute(s, neighbor, true);
  s.fold_image_forces();
  std::printf("# Initialisation : %.3f s\n", seconds(Clock::now() - setup_start));
  std::printf("# Timestep T U P Time\n");
  print_thermo(0, 0.0);

  t_force = t_neigh = t_comm = 0;  // l'initialisation ne compte pas
  const Clock::time_point start = Clock::now();
  laps.last = start;
  for (int step = 1; step <= p.nsteps; ++step) {
    s.first_half_step(p.dt);
    laps.lap(t_other);
    if (step % p.neigh_every == 0) {
      rebuild();
    } else {
      s.update_images();
      laps.lap(t_comm);
    }
    const bool output = step == p.nsteps || (p.thermo_every > 0 && step % p.thermo_every == 0);
    lj.compute(s, neighbor, output);
    laps.lap(t_force);
    s.fold_image_forces();
    laps.lap(t_comm);
    s.second_half_step(p.dt);
    if (output) print_thermo(step, seconds(Clock::now() - start));
    laps.lap(t_other);
  }
  const double t_total = seconds(Clock::now() - start);
  t_other = t_total - t_force - t_neigh - t_comm;  // intégration, thermo, le reste
  const double perf = t_total > 0 ? 1.0 * natoms * p.nsteps / t_total : 0.0;

  std::printf("\n\n# Performance Summary:\n");
  std::printf("# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other "
              "performance perf/thread grep_string t_extra\n");
  std::printf("%i %i %i %i %lf %lf %lf %lf %lf %lf %lf PERF_SUMMARY %lf\n", 1, 1, p.nsteps, natoms,
              t_total, t_force, t_neigh, t_comm, t_other, perf, perf, 0.0);
  return 0;
}
