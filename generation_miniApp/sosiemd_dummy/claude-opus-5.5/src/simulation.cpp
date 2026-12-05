#include "simulation.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <string>

namespace {

constexpr std::uint64_t kVelocitySeed = 12345;  // graine fixe : mêmes vitesses à chaque exécution

using Clock = std::chrono::steady_clock;

double seconds_since(Clock::time_point start) {
  return std::chrono::duration<double>(Clock::now() - start).count();
}

// Chronomètre cumulatif.
class Stopwatch {
 public:
  void start() { begin_ = Clock::now(); }
  void stop() { total_ += seconds_since(begin_); }
  double total() const { return total_; }

 private:
  Clock::time_point begin_;
  double total_ = 0.0;
};

void print_thermo(std::FILE* out, int step, const Thermo& th, double time) {
  std::fprintf(out, "%i %e %e %e %6.3lf\n", step, th.temperature, th.potential, th.pressure, time);
}

// Pic de mémoire résidente du processus (Linux, /proc/self/status), en Mio ; -1 si indisponible.
double peak_memory_mib() {
  std::ifstream status("/proc/self/status");
  std::string line;
  while (std::getline(status, line))
    if (line.rfind("VmHWM:", 0) == 0) return std::stod(line.substr(6)) / 1024.0;
  return -1.0;
}

}  // namespace

Simulation::Simulation(const Params& p)
    : p_(p), box_(make_box(p)), lj_{p.epsilon, p.sigma, p.cutoff}, neighbor_(box_, p.cutoff + p.skin) {
  create_fcc_lattice(p_, atoms_);
  init_velocities(p_.temperature, kVelocitySeed, atoms_);
  neighbor_.build(atoms_);
  sums_ = compute_forces(atoms_, neighbor_, lj_, true);
}

Thermo Simulation::thermo() const {
  const int n = atoms_.nlocal;
  const double mv2 = sum_mv2(atoms_);
  const double shift = sums_.npairs * lj_.phi(lj_.cutoff * lj_.cutoff);  // décalage total en r_c
  Thermo th;
  th.temperature = mv2 / degrees_of_freedom(n);
  th.potential = sums_.energy / n;
  th.pressure = (mv2 + sums_.virial) / (3.0 * box_.volume());
  th.conserved = (0.5 * mv2 + sums_.energy - shift) / n;
  return th;
}

// Pour chaque direction d : |(1/N) Σ_i exp(i k x_i,d)| avec k = 4π/a. Tous les plans {200}
// du réseau CFC sont en phase (valeur 1) ; dans un liquide la valeur tombe à ~1/√N.
// k étant un vecteur du réseau réciproque de la boîte, le repliement périodique est sans effet.
double Simulation::order_parameter() const {
  const double k = 4.0 * kPi / lattice_constant(p_.density);
  const int n = atoms_.nlocal;
  double total = 0.0;
  for (int d = 0; d < 3; ++d) {
    double re = 0.0, im = 0.0;
    for (int i = 0; i < n; ++i) {
      re += std::cos(k * atoms_.x[i][d]);
      im += std::sin(k * atoms_.x[i][d]);
    }
    total += std::hypot(re, im) / n;
  }
  return total / 3.0;
}

void Simulation::run(std::FILE* out) {
  const int n = atoms_.nlocal;
  std::fprintf(out, "# sosieMD : %d atomes, %d x %d x %d mailles CFC, boite %.6g x %.6g x %.6g\n", n, p_.nx,
               p_.ny, p_.nz, box_.length[0], box_.length[1], box_.length[2]);
  std::fprintf(out, "# dt %g, T0 %g, densite %g, epsilon %g, sigma %g, r_c %g, peau %g, K %d, A %d\n", p_.dt,
               p_.temperature, p_.density, p_.epsilon, p_.sigma, p_.cutoff, p_.skin, p_.neigh_every,
               p_.thermo_every);
  std::fprintf(out, "# Timestep T U P Time\n");

  const Thermo first = thermo();
  print_thermo(out, 0, first, 0.0);
  double max_drift = 0.0, last_conserved = first.conserved;
  const double order_start = order_parameter();

  Stopwatch force_time, neigh_time;
  const double dt = p_.dt, half_dt = 0.5 * p_.dt;
  const Clock::time_point loop_start = Clock::now();

  for (int step = 1; step <= p_.nsteps; ++step) {
    const bool output = (p_.thermo_every > 0 && step % p_.thermo_every == 0) || step == p_.nsteps;

    // Verlet vitesse (masse 1), première moitié : v(t + dt/2) puis x(t + dt).
    for (int i = 0; i < n; ++i)
      for (int d = 0; d < 3; ++d) {
        atoms_.v[i][d] += half_dt * atoms_.f[i][d];
        atoms_.x[i][d] += dt * atoms_.v[i][d];
      }

    if (step % p_.neigh_every == 0) {
      neigh_time.start();
      neighbor_.build(atoms_);
      neigh_time.stop();
    } else {
      neighbor_.update_ghosts(atoms_);
    }

    force_time.start();
    sums_ = compute_forces(atoms_, neighbor_, lj_, output);
    force_time.stop();

    // Seconde moitié : v(t + dt) avec les forces F(t + dt).
    for (int i = 0; i < n; ++i)
      for (int d = 0; d < 3; ++d) atoms_.v[i][d] += half_dt * atoms_.f[i][d];

    if (output) {
      const Thermo th = thermo();
      max_drift = std::max(max_drift, std::abs(th.conserved - first.conserved));
      last_conserved = th.conserved;
      print_thermo(out, step, th, seconds_since(loop_start));
    }
  }
  const double t_total = seconds_since(loop_start);

  // Diagnostics physiques (lignes libres).
  Vec3 momentum{};
  for (int i = 0; i < n; ++i)
    for (int d = 0; d < 3; ++d) momentum[d] += atoms_.v[i][d];
  std::fprintf(out, "# Energie conservee par atome (cinetique + LJ decale en r_c) : debut %.9f fin %.9f "
                    "ecart max %.3e\n", first.conserved, last_conserved, max_drift);
  std::fprintf(out, "# Quantite de mouvement totale / N : %.3e %.3e %.3e\n", momentum[0] / n, momentum[1] / n,
               momentum[2] / n);
  std::fprintf(out, "# Parametre d'ordre CFC (1 cristal, ~0 liquide) : debut %.4f fin %.4f\n", order_start,
               order_parameter());
  const double peak = peak_memory_mib();
  if (peak >= 0.0) std::fprintf(out, "# Memoire maximale (VmHWM) : %.1f Mio\n", peak);

  // Bilan de performance (format imposé).
  const double t_force = force_time.total(), t_neigh = neigh_time.total(), t_comm = 0.0;
  const double t_other = t_total - t_force - t_neigh - t_comm;
  const double performance = t_total > 0.0 ? static_cast<double>(n) * p_.nsteps / t_total : 0.0;
  std::fprintf(out, "# Performance Summary:\n");
  std::fprintf(out, "# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other performance "
                    "perf/thread grep_string t_extra\n");
  std::fprintf(out, "%i %i %i %i %lf %lf %lf %lf %lf %lf %lf PERF_SUMMARY %lf\n", 1, 1, p_.nsteps, n, t_total,
               t_force, t_neigh, t_comm, t_other, performance, performance, 0.0);
}
