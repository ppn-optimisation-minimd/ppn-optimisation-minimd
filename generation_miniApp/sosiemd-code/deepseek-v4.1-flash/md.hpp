#ifndef SOSIEMD_MD_HPP
#define SOSIEMD_MD_HPP

#include <cstddef>
#include <vector>

struct Config {
  int nx = 32;
  int ny = 32;
  int nz = 32;
  int ntimes = 20;
  int neigh_every = 20;
  int thermo_nstat = 100;
  double epsilon = 1.0;
  double sigma = 1.0;
  double dt = 0.005;
  double t_request = 1.44;
  double rho = 0.8442;
  double force_cut = 2.5;
  double neigh_skin = 0.30;
};

class Simulation {
public:
  explicit Simulation(const Config &config);

  void setup();
  void run();

  long long natoms() const { return nlocal_; }
  int steps() const { return cfg_.ntimes; }
  double t_total() const { return t_total_; }
  double t_force() const { return t_force_; }
  double t_neigh() const { return t_neigh_; }
  double t_comm() const { return t_comm_; }

private:
  struct Swap {
    int firstrecv;
    int dim;
    int shift;
    std::vector<int> src;
  };

  Config cfg_;

  double lx_ = 0.0, ly_ = 0.0, lz_ = 0.0;
  double cutneigh_ = 0.0, cutforcesq_ = 0.0;
  double sigma6_ = 1.0;
  double dof_ = 1.0, t_scale_ = 0.0, p_scale_ = 0.0;

  std::vector<double> x_, y_, z_;
  std::vector<double> vx_, vy_, vz_;
  std::vector<double> fx_, fy_, fz_;

  int nlocal_ = 0;
  int nghost_ = 0;
  int nall_ = 0;

  double eng_ = 0.0;
  double virial_ = 0.0;

  int nbinx_ = 0, nbiny_ = 0, nbinz_ = 0;
  int mbinx_ = 0, mbiny_ = 0, mbinz_ = 0;
  int mbinxlo_ = 0, mbinylo_ = 0, mbinzlo_ = 0;
  int mbins_ = 0;
  double binsizex_ = 0.0, binsizey_ = 0.0, binsizez_ = 0.0;
  double bininvx_ = 0.0, bininvy_ = 0.0, bininvz_ = 0.0;
  int atoms_per_bin_ = 8;
  std::vector<int> bincount_;
  std::vector<int> bins_;
  std::vector<int> stencil_;

  int nmax_ = 0;
  int maxneighs_ = 100;
  std::vector<int> numneigh_;
  std::vector<int> neighbors_;

  std::vector<Swap> swaps_;

  double t_total_ = 0.0;
  double t_force_ = 0.0;
  double t_neigh_ = 0.0;
  double t_comm_ = 0.0;

  void make_box();
  void setup_neighbor();
  void create_atoms();
  void create_velocity();
  void pbc();
  void borders();
  void communicate();
  void reverse_communicate();
  void build_neighbors();
  void bin_atoms(int count);
  void sort_atoms();
  void compute_forces(bool need_energy);
  void initial_integrate();
  void final_integrate();

  int coord2bin(double x, double y, double z) const;
  double bindist(int i, int j, int k) const;

  double temperature() const;
  double energy_per_atom() const;
  double pressure(double temperature) const;
  void thermo_line(int step, double elapsed);
};

#endif
