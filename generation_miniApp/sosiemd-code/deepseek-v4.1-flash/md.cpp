#include "md.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {

constexpr double kFactor = 0.999;
constexpr double kSmall = 1.0e-6;
constexpr int kSubboxDim = 8;

using Clock = std::chrono::steady_clock;

double seconds(Clock::time_point a, Clock::time_point b) {
  return std::chrono::duration<double>(b - a).count();
}

double park_miller(int &idum) {
  constexpr int ia = 16807;
  constexpr int im = 2147483647;
  constexpr int iq = 127773;
  constexpr int ir = 2836;
  int k = idum / iq;
  idum = ia * (idum - k * iq) - ir * k;
  if (idum < 0)
    idum += im;
  return (1.0 / im) * idum;
}

} // namespace

Simulation::Simulation(const Config &config) : cfg_(config) {}

void Simulation::make_box() {
  double lattice = std::pow(4.0 / cfg_.rho, 1.0 / 3.0);
  lx_ = cfg_.nx * lattice;
  ly_ = cfg_.ny * lattice;
  lz_ = cfg_.nz * lattice;
  cutneigh_ = cfg_.force_cut + cfg_.neigh_skin;
  cutforcesq_ = cfg_.force_cut * cfg_.force_cut;
  double s2 = cfg_.sigma * cfg_.sigma;
  sigma6_ = s2 * s2 * s2;
}

void Simulation::create_atoms() {
  double lattice = std::pow(4.0 / cfg_.rho, 1.0 / 3.0);
  double alat = lattice;
  int natoms = 4 * cfg_.nx * cfg_.ny * cfg_.nz;

  x_.assign(natoms, 0.0);
  y_.assign(natoms, 0.0);
  z_.assign(natoms, 0.0);
  vx_.assign(natoms, 0.0);
  vy_.assign(natoms, 0.0);
  vz_.assign(natoms, 0.0);
  fx_.assign(natoms, 0.0);
  fy_.assign(natoms, 0.0);
  fz_.assign(natoms, 0.0);
  nlocal_ = 0;
  nghost_ = 0;
  nall_ = 0;

  int ilo = static_cast<int>(0.0 / (0.5 * alat) - 1);
  int ihi = static_cast<int>(lx_ / (0.5 * alat) + 1);
  int jlo = static_cast<int>(0.0 / (0.5 * alat) - 1);
  int jhi = static_cast<int>(ly_ / (0.5 * alat) + 1);
  int klo = static_cast<int>(0.0 / (0.5 * alat) - 1);
  int khi = static_cast<int>(lz_ / (0.5 * alat) + 1);

  ilo = std::max(ilo, 0);
  ihi = std::min(ihi, 2 * cfg_.nx - 1);
  jlo = std::max(jlo, 0);
  jhi = std::min(jhi, 2 * cfg_.ny - 1);
  klo = std::max(klo, 0);
  khi = std::min(khi, 2 * cfg_.nz - 1);

  int sx = 0, sy = 0, sz = 0;
  int ox = 0, oy = 0, oz = 0;

  while (oz * kSubboxDim <= khi) {
    int k = oz * kSubboxDim + sz;
    int j = oy * kSubboxDim + sy;
    int i = ox * kSubboxDim + sx;

    if (((i + j + k) % 2 == 0) && (i >= ilo) && (i <= ihi) &&
        (j >= jlo) && (j <= jhi) && (k >= klo) && (k <= khi)) {
      double xt = 0.5 * alat * i;
      double yt = 0.5 * alat * j;
      double zt = 0.5 * alat * k;

      if (xt >= 0.0 && xt < lx_ && yt >= 0.0 && yt < ly_ && zt >= 0.0 &&
          zt < lz_) {
        int n = k * (2 * cfg_.ny) * (2 * cfg_.nx) + j * (2 * cfg_.nx) + i + 1;
        for (int m = 0; m < 5; ++m)
          park_miller(n);
        double vxt = park_miller(n);
        for (int m = 0; m < 5; ++m)
          park_miller(n);
        double vyt = park_miller(n);
        for (int m = 0; m < 5; ++m)
          park_miller(n);
        double vzt = park_miller(n);

        int a = nlocal_++;
        x_[a] = xt;
        y_[a] = yt;
        z_[a] = zt;
        vx_[a] = vxt;
        vy_[a] = vyt;
        vz_[a] = vzt;
      }
    }

    ++sx;
    if (sx == kSubboxDim) {
      sx = 0;
      ++sy;
    }
    if (sy == kSubboxDim) {
      sy = 0;
      ++sz;
    }
    if (sz == kSubboxDim) {
      sz = 0;
      ++ox;
    }
    if (ox * kSubboxDim > ihi) {
      ox = 0;
      ++oy;
    }
    if (oy * kSubboxDim > jhi) {
      oy = 0;
      ++oz;
    }
  }

  if (nlocal_ != natoms) {
    std::fprintf(stderr, "sosieMD: internal error creating atoms (%d/%d)\n",
                 nlocal_, natoms);
    std::exit(1);
  }
  nall_ = nlocal_;
}

double Simulation::temperature() const {
  double sum = 0.0;
  for (int i = 0; i < nlocal_; ++i)
    sum += (vx_[i] * vx_[i] + vy_[i] * vy_[i] + vz_[i] * vz_[i]);
  return sum * t_scale_;
}

double Simulation::energy_per_atom() const {
  double e = eng_;
  e *= 2.0;
  e *= 0.5;
  return e / static_cast<double>(nlocal_);
}

double Simulation::pressure(double t) const {
  return (t * dof_ + virial_) * p_scale_;
}

void Simulation::create_velocity() {
  double vxtot = 0.0, vytot = 0.0, vztot = 0.0;
  for (int i = 0; i < nlocal_; ++i) {
    vxtot += vx_[i];
    vytot += vy_[i];
    vztot += vz_[i];
  }
  vxtot /= static_cast<double>(nlocal_);
  vytot /= static_cast<double>(nlocal_);
  vztot /= static_cast<double>(nlocal_);

  for (int i = 0; i < nlocal_; ++i) {
    vx_[i] -= vxtot;
    vy_[i] -= vytot;
    vz_[i] -= vztot;
  }

  double t = temperature();
  double factor = std::sqrt(cfg_.t_request / t);
  for (int i = 0; i < nlocal_; ++i) {
    vx_[i] *= factor;
    vy_[i] *= factor;
    vz_[i] *= factor;
  }
}

void Simulation::pbc() {
  for (int i = 0; i < nlocal_; ++i) {
    if (x_[i] < 0.0)
      x_[i] += lx_;
    if (x_[i] >= lx_)
      x_[i] -= lx_;
    if (y_[i] < 0.0)
      y_[i] += ly_;
    if (y_[i] >= ly_)
      y_[i] -= ly_;
    if (z_[i] < 0.0)
      z_[i] += lz_;
    if (z_[i] >= lz_)
      z_[i] -= lz_;
  }
}

void Simulation::setup_neighbor() {
  nbinx_ = static_cast<int>((5.0 / 6.0) * cfg_.nx);
  nbiny_ = static_cast<int>((5.0 / 6.0) * cfg_.ny);
  nbinz_ = static_cast<int>((5.0 / 6.0) * cfg_.nz);
  if (nbinx_ == 0)
    nbinx_ = 1;
  if (nbiny_ == 0)
    nbiny_ = 1;
  if (nbinz_ == 0)
    nbinz_ = 1;

  double cutneighsq = cutneigh_ * cutneigh_;

  binsizex_ = lx_ / nbinx_;
  binsizey_ = ly_ / nbiny_;
  binsizez_ = lz_ / nbinz_;
  bininvx_ = 1.0 / binsizex_;
  bininvy_ = 1.0 / binsizey_;
  bininvz_ = 1.0 / binsizez_;

  double coord;

  coord = 0.0 - cutneigh_ - kSmall * lx_;
  mbinxlo_ = static_cast<int>(coord * bininvx_);
  if (coord < 0.0)
    mbinxlo_ -= 1;

  coord = lx_ + cutneigh_ + kSmall * lx_;
  int mbinxhi = static_cast<int>(coord * bininvx_);

  coord = 0.0 - cutneigh_ - kSmall * ly_;
  mbinylo_ = static_cast<int>(coord * bininvy_);
  if (coord < 0.0)
    mbinylo_ -= 1;

  coord = ly_ + cutneigh_ + kSmall * ly_;
  int mbinyhi = static_cast<int>(coord * bininvy_);

  coord = 0.0 - cutneigh_ - kSmall * lz_;
  mbinzlo_ = static_cast<int>(coord * bininvz_);
  if (coord < 0.0)
    mbinzlo_ -= 1;

  coord = lz_ + cutneigh_ + kSmall * lz_;
  int mbinzhi = static_cast<int>(coord * bininvz_);

  mbinxlo_ -= 1;
  mbinxhi += 1;
  mbinx_ = mbinxhi - mbinxlo_ + 1;

  mbinylo_ -= 1;
  mbinyhi += 1;
  mbiny_ = mbinyhi - mbinylo_ + 1;

  mbinzlo_ -= 1;
  mbinzhi += 1;
  mbinz_ = mbinzhi - mbinzlo_ + 1;

  int nextx = static_cast<int>(cutneigh_ * bininvx_);
  if (nextx * binsizex_ < kFactor * cutneigh_)
    ++nextx;
  int nexty = static_cast<int>(cutneigh_ * bininvy_);
  if (nexty * binsizey_ < kFactor * cutneigh_)
    ++nexty;
  int nextz = static_cast<int>(cutneigh_ * bininvz_);
  if (nextz * binsizez_ < kFactor * cutneigh_)
    ++nextz;

  stencil_.clear();
  stencil_.push_back(0);

  for (int k = 0; k <= nextz; ++k) {
    for (int j = -nexty; j <= nexty; ++j) {
      for (int i = -nextx; i <= nextx; ++i) {
        if (k > 0 || j > 0 || (j == 0 && i > 0)) {
          if (bindist(i, j, k) < cutneighsq)
            stencil_.push_back(k * mbiny_ * mbinx_ + j * mbinx_ + i);
        }
      }
    }
  }

  mbins_ = mbinx_ * mbiny_ * mbinz_;
  atoms_per_bin_ = 8;
  bincount_.assign(mbins_, 0);
  bins_.assign(static_cast<size_t>(mbins_) * atoms_per_bin_, 0);
}

double Simulation::bindist(int i, int j, int k) const {
  double delx, dely, delz;
  if (i > 0)
    delx = (i - 1) * binsizex_;
  else if (i == 0)
    delx = 0.0;
  else
    delx = (i + 1) * binsizex_;

  if (j > 0)
    dely = (j - 1) * binsizey_;
  else if (j == 0)
    dely = 0.0;
  else
    dely = (j + 1) * binsizey_;

  if (k > 0)
    delz = (k - 1) * binsizez_;
  else if (k == 0)
    delz = 0.0;
  else
    delz = (k + 1) * binsizez_;

  return delx * delx + dely * dely + delz * delz;
}

int Simulation::coord2bin(double x, double y, double z) const {
  int ix, iy, iz;
  if (x >= lx_)
    ix = static_cast<int>((x - lx_) * bininvx_) + nbinx_ - mbinxlo_;
  else if (x >= 0.0)
    ix = static_cast<int>(x * bininvx_) - mbinxlo_;
  else
    ix = static_cast<int>(x * bininvx_) - mbinxlo_ - 1;

  if (y >= ly_)
    iy = static_cast<int>((y - ly_) * bininvy_) + nbiny_ - mbinylo_;
  else if (y >= 0.0)
    iy = static_cast<int>(y * bininvy_) - mbinylo_;
  else
    iy = static_cast<int>(y * bininvy_) - mbinylo_ - 1;

  if (z >= lz_)
    iz = static_cast<int>((z - lz_) * bininvz_) + nbinz_ - mbinzlo_;
  else if (z >= 0.0)
    iz = static_cast<int>(z * bininvz_) - mbinzlo_;
  else
    iz = static_cast<int>(z * bininvz_) - mbinzlo_ - 1;

  return iz * mbiny_ * mbinx_ + iy * mbinx_ + ix + 1;
}

void Simulation::bin_atoms(int count) {
  int n = count < 0 ? nlocal_ + nghost_ : count;
  bool resize = true;
  while (resize) {
    resize = false;
    std::fill(bincount_.begin(), bincount_.end(), 0);
    for (int i = 0; i < n; ++i) {
      int ibin = coord2bin(x_[i], y_[i], z_[i]);
      if (bincount_[ibin] < atoms_per_bin_) {
        bins_[static_cast<size_t>(ibin) * atoms_per_bin_ +
              bincount_[ibin]] = i;
        ++bincount_[ibin];
      } else {
        resize = true;
      }
    }
    if (resize) {
      atoms_per_bin_ *= 2;
      bins_.assign(static_cast<size_t>(mbins_) * atoms_per_bin_, 0);
    }
  }
}

void Simulation::borders() {
  nghost_ = 0;
  nall_ = nlocal_;
  swaps_.clear();

  for (int dim = 0; dim < 3; ++dim) {
    double length = dim == 0 ? lx_ : (dim == 1 ? ly_ : lz_);
    int need = static_cast<int>(cutneigh_ / length) + 1;
    int nlast = 0;
    int nfirst = 0;

    for (int ineed = 0; ineed < 2 * need; ++ineed) {
      double lo, hi;
      int shift;
      int m = ineed / 2;
      if (ineed % 2 == 0) {
        int nbox = m;
        lo = nbox * length;
        hi = std::min(cutneigh_, (nbox + 1) * length);
        shift = 1;
        nfirst = nlast;
        nlast = nlocal_ + nghost_;
      } else {
        int nbox = -m;
        hi = (nbox + 1) * length;
        lo = std::max(length - cutneigh_, nbox * length);
        shift = -1;
      }

      std::vector<int> sel;
      for (int i = nfirst; i < nlast; ++i) {
        double c = dim == 0 ? x_[i] : (dim == 1 ? y_[i] : z_[i]);
        if (c >= lo && c <= hi)
          sel.push_back(i);
      }

      int nsrc = static_cast<int>(sel.size());
      int firstrecv = nlocal_ + nghost_;
      int newall = firstrecv + nsrc;
      if (static_cast<int>(x_.size()) < newall) {
        x_.resize(newall);
        y_.resize(newall);
        z_.resize(newall);
        vx_.resize(newall);
        vy_.resize(newall);
        vz_.resize(newall);
        fx_.resize(newall);
        fy_.resize(newall);
        fz_.resize(newall);
      }

      for (int k = 0; k < nsrc; ++k) {
        int s = sel[k];
        int g = firstrecv + k;
        x_[g] = x_[s] + (dim == 0 ? shift * lx_ : 0.0);
        y_[g] = y_[s] + (dim == 1 ? shift * ly_ : 0.0);
        z_[g] = z_[s] + (dim == 2 ? shift * lz_ : 0.0);
      }

      swaps_.push_back(Swap{firstrecv, dim, shift, std::move(sel)});
      nghost_ += nsrc;
      nall_ = nlocal_ + nghost_;
    }
  }
}

void Simulation::communicate() {
  for (const Swap &sw : swaps_) {
    for (int k = 0; k < static_cast<int>(sw.src.size()); ++k) {
      int s = sw.src[k];
      int g = sw.firstrecv + k;
      x_[g] = x_[s] + (sw.dim == 0 ? sw.shift * lx_ : 0.0);
      y_[g] = y_[s] + (sw.dim == 1 ? sw.shift * ly_ : 0.0);
      z_[g] = z_[s] + (sw.dim == 2 ? sw.shift * lz_ : 0.0);
    }
  }
}

void Simulation::reverse_communicate() {
  for (int s = static_cast<int>(swaps_.size()) - 1; s >= 0; --s) {
    const Swap &sw = swaps_[s];
    for (int k = 0; k < static_cast<int>(sw.src.size()); ++k) {
      int g = sw.firstrecv + k;
      int o = sw.src[k];
      fx_[o] += fx_[g];
      fy_[o] += fy_[g];
      fz_[o] += fz_[g];
    }
  }
}

void Simulation::sort_atoms() {
  bin_atoms(nlocal_);

  std::vector<int> binpos = bincount_;
  for (int i = 1; i < mbins_; ++i)
    binpos[i] += binpos[i - 1];

  std::vector<double> nx(nlocal_), ny(nlocal_), nz(nlocal_);
  std::vector<double> nvx(nlocal_), nvy(nlocal_), nvz(nlocal_);

  for (int b = 0; b < mbins_; ++b) {
    int start = b > 0 ? binpos[b - 1] : 0;
    int count = binpos[b] - start;
    for (int k = 0; k < count; ++k) {
      int dst = start + k;
      int src = bins_[static_cast<size_t>(b) * atoms_per_bin_ + k];
      nx[dst] = x_[src];
      ny[dst] = y_[src];
      nz[dst] = z_[src];
      nvx[dst] = vx_[src];
      nvy[dst] = vy_[src];
      nvz[dst] = vz_[src];
    }
  }

  for (int i = 0; i < nlocal_; ++i) {
    x_[i] = nx[i];
    y_[i] = ny[i];
    z_[i] = nz[i];
    vx_[i] = nvx[i];
    vy_[i] = nvy[i];
    vz_[i] = nvz[i];
  }
}

void Simulation::build_neighbors() {
  int nall = nlocal_ + nghost_;
  if (nall > nmax_) {
    nmax_ = nall;
    numneigh_.resize(nmax_);
    neighbors_.resize(static_cast<size_t>(nmax_) * maxneighs_);
  }

  double cutneighsq = cutneigh_ * cutneigh_;

  while (true) {
    bin_atoms(nall);
    bool grow = false;

    for (int i = 0; i < nlocal_ && !grow; ++i) {
      size_t row = static_cast<size_t>(i) * maxneighs_;
      int n = 0;
      double xt = x_[i], yt = y_[i], zt = z_[i];
      int ibin = coord2bin(xt, yt, zt);

      for (int st : stencil_) {
        int jbin = ibin + st;
        int start = jbin * atoms_per_bin_;
        int cnt = bincount_[jbin];
        bool same = (ibin == jbin);

        for (int m = 0; m < cnt; ++m) {
          int j = bins_[start + m];
          if (same) {
            if (j == i)
              continue;
            if (j < i)
              continue;
            if (j >= nlocal_) {
              if (z_[j] < zt)
                continue;
              if (z_[j] == zt && y_[j] < yt)
                continue;
              if (z_[j] == zt && y_[j] == yt && x_[j] < xt)
                continue;
            }
          }

          double dx = xt - x_[j];
          double dy = yt - y_[j];
          double dz = zt - z_[j];
          double rsq = dx * dx + dy * dy + dz * dz;
          if (rsq <= cutneighsq) {
            if (n == maxneighs_) {
              grow = true;
              break;
            }
            neighbors_[row + n] = j;
            ++n;
          }
        }
        if (grow)
          break;
      }

      if (!grow)
        numneigh_[i] = n;
    }

    if (!grow)
      break;

    maxneighs_ = std::max(maxneighs_ + 1, static_cast<int>(maxneighs_ * 1.2));
    size_t need = static_cast<size_t>(nmax_) * maxneighs_;
    if (neighbors_.size() < need)
      neighbors_.resize(need);
  }
}

void Simulation::compute_forces(bool need_energy) {
  double epsilon = cfg_.epsilon;
  int nall = nlocal_ + nghost_;

  for (int i = 0; i < nall; ++i) {
    fx_[i] = 0.0;
    fy_[i] = 0.0;
    fz_[i] = 0.0;
  }

  double eng = 0.0;
  double virial = 0.0;

  for (int i = 0; i < nlocal_; ++i) {
    size_t row = static_cast<size_t>(i) * maxneighs_;
    int nn = numneigh_[i];
    double xt = x_[i], yt = y_[i], zt = z_[i];
    double fix = 0.0, fiy = 0.0, fiz = 0.0;

    for (int k = 0; k < nn; ++k) {
      int j = neighbors_[row + k];
      double dx = xt - x_[j];
      double dy = yt - y_[j];
      double dz = zt - z_[j];
      double rsq = dx * dx + dy * dy + dz * dz;

      if (rsq < cutforcesq_) {
        double sr2 = 1.0 / rsq;
        double sr6 = sr2 * sr2 * sr2 * sigma6_;
        double force = 48.0 * sr6 * (sr6 - 0.5) * sr2 * epsilon;

        fix += dx * force;
        fiy += dy * force;
        fiz += dz * force;

        fx_[j] -= dx * force;
        fy_[j] -= dy * force;
        fz_[j] -= dz * force;

        if (need_energy) {
          eng += (4.0 * sr6 * (sr6 - 1.0)) * epsilon;
          virial += (dx * dx + dy * dy + dz * dz) * force;
        }
      }
    }

    fx_[i] += fix;
    fy_[i] += fiy;
    fz_[i] += fiz;
  }

  eng_ = eng;
  virial_ = virial;
}

void Simulation::initial_integrate() {
  double half_dt = 0.5 * cfg_.dt;
  for (int i = 0; i < nlocal_; ++i) {
    vx_[i] += half_dt * fx_[i];
    vy_[i] += half_dt * fy_[i];
    vz_[i] += half_dt * fz_[i];
    x_[i] += cfg_.dt * vx_[i];
    y_[i] += cfg_.dt * vy_[i];
    z_[i] += cfg_.dt * vz_[i];
  }
}

void Simulation::final_integrate() {
  double half_dt = 0.5 * cfg_.dt;
  for (int i = 0; i < nlocal_; ++i) {
    vx_[i] += half_dt * fx_[i];
    vy_[i] += half_dt * fy_[i];
    vz_[i] += half_dt * fz_[i];
  }
}

void Simulation::thermo_line(int step, double elapsed) {
  double t = temperature();
  double u = energy_per_atom();
  double p = pressure(t);
  std::printf("%i %e %e %e %6.3lf\n", step, t, u, p, elapsed);
}

void Simulation::setup() {
  make_box();
  setup_neighbor();
  create_atoms();
  dof_ = static_cast<double>(nlocal_ * 3 - 3);
  t_scale_ = 1.0 / dof_;
  p_scale_ = 1.0 / (3.0 * lx_ * ly_ * lz_);
  create_velocity();

  pbc();
  borders();
  build_neighbors();
  compute_forces(true);
  reverse_communicate();
}

void Simulation::run() {
  std::printf("# Timestep T U P Time\n");
  thermo_line(0, 0.0);

  const int ntimes = cfg_.ntimes;
  const int nstat = cfg_.thermo_nstat;
  const int neigh_every = cfg_.neigh_every;

  auto wall_start = Clock::now();
  int next_sort = neigh_every;

  for (int n = 0; n < ntimes; ++n) {
    initial_integrate();

    auto c0 = Clock::now();
    if ((n + 1) % neigh_every != 0) {
      communicate();
      t_comm_ += seconds(c0, Clock::now());
    } else {
      pbc();
      if (n + 1 >= next_sort) {
        sort_atoms();
        next_sort += neigh_every;
      }
      borders();
      t_comm_ += seconds(c0, Clock::now());

      auto n0 = Clock::now();
      build_neighbors();
      t_neigh_ += seconds(n0, Clock::now());
    }

    bool need_energy =
        (nstat != 0 && (n + 1) % nstat == 0) || (n + 1 == ntimes);

    auto f0 = Clock::now();
    compute_forces(need_energy);
    t_force_ += seconds(f0, Clock::now());

    auto r0 = Clock::now();
    reverse_communicate();
    t_comm_ += seconds(r0, Clock::now());

    final_integrate();

    if (nstat != 0 && (n + 1) % nstat == 0)
      thermo_line(n + 1, seconds(wall_start, Clock::now()));
  }

  t_total_ = seconds(wall_start, Clock::now());

  bool printed_last =
      (nstat == 0) ? false : (ntimes % nstat == 0);
  if (ntimes > 0 && !printed_last)
    thermo_line(ntimes, t_total_);

  double other = t_total_ - t_force_ - t_neigh_ - t_comm_;
  if (other < 0.0)
    other = 0.0;

  double perf = 0.0;
  if (t_total_ > 0.0)
    perf = static_cast<double>(nlocal_) * ntimes / t_total_;

  std::printf("\n\n# Performance Summary:\n");
  std::printf("# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh "
              "t_comm t_other performance perf/thread grep_string t_extra\n");
  std::printf(
      "1 1 %i %i %lf %lf %lf %lf %lf %lf %lf PERF_SUMMARY %lf\n\n\n",
      ntimes, nlocal_, t_total_, t_force_, t_neigh_, t_comm_, other, perf,
      perf, 0.0);
}
