// sosieMD : simulation de dynamique moléculaire Lennard-Jones sur un seul
// thread et un seul processus. Réplique du cas LJ de miniMD (Mantevo,
// variante ref) : même état initial, même physique, même intégration,
// mêmes grandeurs affichées (T, U, P).
//
// Ce qui est repris de miniMD :
//   - le générateur aléatoire Park-Miller et sa graine par atome
//     (n = k*(2*ny)*(2*nx) + j*(2*nx) + i + 1, 5 appels jetés entre
//      chaque composante de vitesse) ;
//   - le réseau FCC de pas alat = (4/rho)^(1/3), un atome sur 2
//     ((i+j+k) pair), natoms = 4*nx*ny*nz ;
//   - la mise à zéro du centre de masse puis le recalage des vitesses
//     à la température demandée ;
//   - l'intégrateur Velocity-Verlet (dtforce = dt/2) ;
//   - les forces LJ à coupure 2.5, images périodiques par la méthode de
//     l'image minimale (équivalent aux atomes fantômes de miniMD en un
//     seul processus) ;
//   - la liste de voisins par cellules (coupure 2.5 + peau 0.3),
//     reconstruite au pas 0 puis tous les K pas ;
//   - les grandeurs affichées : T = somme(v^2)/(3N-3),
//     U = énergie LJ par atome, P = (T*(3N-3) + virial)/(3V) ;
//   - la cadence d'affichage : pas 0, pas multiples de A, dernier pas.
// Ce qui est laissé de côté : MPI, OpenMP, EAM, unités metal, fichiers
// de données, tri des atomes (sans effet sur T, U, P), sortie YAML,
// atomes fantômes explicites (remplacés par l'image minimale).
#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// ------------------------------------------------------------------ paramètres
struct Params
{
  double epsilon, sigma;
  int nx, ny, nz;      // nombre de mailles par direction
  int nsteps;          // nombre de pas
  double dt;           // pas de temps
  double t_request;    // température initiale
  double rho;          // densité
  int reneigh;         // reconstruction des listes tous les K pas
  double rcut, skin;   // rayon de coupure des forces, épaisseur de peau
  int nstat;           // affichage tous les A pas (0 : pas 0 et dernier)
};

static void usage()
{
  printf("Usage: ./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]\n");
}

static int parse_input(const char* filename, Params& p)
{
  FILE* fp = fopen(filename, "r");
  if (!fp) {
    fprintf(stderr, "Erreur : impossible d'ouvrir le fichier d'entrée '%s'\n", filename);
    return 1;
  }

  // les deux premières lignes sont ignorées
  char line[512];
  for (int i = 0; i < 2; i++)
    if (!fgets(line, sizeof line, fp)) { fclose(fp); return 1; }

  // lit la ligne suivante et conserve les N premiers jetons ; le texte
  // libre qui suit les valeurs est ignoré, comme dans miniMD
  std::vector<std::string> tok;
  auto get = [&](int n) -> bool {
    tok.clear();
    if (!fgets(line, sizeof line, fp)) return false;
    char* h = strchr(line, '#');
    if (h) *h = '\0';
    const char* s = line;
    for (int i = 0; i < n; i++) {
      while (*s && std::isspace(static_cast<unsigned char>(*s))) s++;
      const char* e = s;
      while (*e && !std::isspace(static_cast<unsigned char>(*e))) e++;
      if (e == s) return false;
      tok.push_back(std::string(s, e));
      s = e;
    }
    return true;
  };

  if (!get(1) || tok[0] != "lj") {
    fprintf(stderr, "Erreur : unités inconnues (seul 'lj' est géré)\n");
    fclose(fp); return 1;
  }
  if (!get(1) || tok[0] != "none") {
    fprintf(stderr, "Erreur : fichier de données (seul 'none' est géré)\n");
    fclose(fp); return 1;
  }
  if (!get(1) || tok[0] != "lj") {
    fprintf(stderr, "Erreur : type de force (seul 'lj' est géré)\n");
    fclose(fp); return 1;
  }
  // epsilon sigma
  if (!get(2) || std::sscanf(tok[0].c_str(), "%le", &p.epsilon) != 1 ||
      std::sscanf(tok[1].c_str(), "%le", &p.sigma) != 1) {
    fprintf(stderr, "Erreur : paramètres epsilon sigma illisibles\n");
    fclose(fp); return 1;
  }
  // nx ny nz
  if (!get(3) || std::sscanf(tok[0].c_str(), "%d", &p.nx) != 1 ||
      std::sscanf(tok[1].c_str(), "%d", &p.ny) != 1 ||
      std::sscanf(tok[2].c_str(), "%d", &p.nz) != 1) {
    fprintf(stderr, "Erreur : nx ny nz illisibles\n");
    fclose(fp); return 1;
  }
  // nsteps
  if (!get(1) || std::sscanf(tok[0].c_str(), "%d", &p.nsteps) != 1) {
    fprintf(stderr, "Erreur : nombre de pas illisible\n");
    fclose(fp); return 1;
  }
  // dt
  if (!get(1) || std::sscanf(tok[0].c_str(), "%le", &p.dt) != 1) {
    fprintf(stderr, "Erreur : pas de temps illisible\n");
    fclose(fp); return 1;
  }
  // t_request
  if (!get(1) || std::sscanf(tok[0].c_str(), "%le", &p.t_request) != 1) {
    fprintf(stderr, "Erreur : température initiale illisible\n");
    fclose(fp); return 1;
  }
  // rho
  if (!get(1) || std::sscanf(tok[0].c_str(), "%le", &p.rho) != 1) {
    fprintf(stderr, "Erreur : densité illisible\n");
    fclose(fp); return 1;
  }
  // reneigh
  if (!get(1) || std::sscanf(tok[0].c_str(), "%d", &p.reneigh) != 1) {
    fprintf(stderr, "Erreur : fréquence de reconvoisinage illisible\n");
    fclose(fp); return 1;
  }
  // rcut skin
  if (!get(2) || std::sscanf(tok[0].c_str(), "%le", &p.rcut) != 1 ||
      std::sscanf(tok[1].c_str(), "%le", &p.skin) != 1) {
    fprintf(stderr, "Erreur : rayon de coupure / peau illisibles\n");
    fclose(fp); return 1;
  }
  // nstat
  if (!get(1) || std::sscanf(tok[0].c_str(), "%d", &p.nstat) != 1) {
    fprintf(stderr, "Erreur : fréquence d'affichage illisible\n");
    fclose(fp); return 1;
  }

  fclose(fp);
  return 0;
}

// ------------------------------------------------------- générateur aléatoire
// Park-Miller, exactement comme miniMD (setup.cpp)
static double random_pm(int* idum)
{
  const int IA = 16807, IM = 2147483647, IQ = 127773, IR = 2836;
  const double AM = 1.0 / IM;
  int k = (*idum) / IQ;
  *idum = IA * (*idum - k * IQ) - IR * k;
  if (*idum < 0) *idum += IM;
  return AM * (*idum);
}

// ------------------------------------------------------------- la simulation
struct Sim
{
  // boîte
  int nx, ny, nz;
  double alat, xprd, yprd, zprd;
  double halfxprd, halfyprd, halfzprd;

  // paramètres physiques
  double eps, sigma, sigma6;
  double cutforcesq, cutneighsq;
  double dt, dtforce;
  int reneigh, nstat, nsteps;

  // atomes : tableaux plans, composante d de l'atome i en a[i*3+d]
  int natoms = 0;
  std::vector<double> x, v, f;

  // liste de voisins construite par cellules (comme miniMD : même grille,
  // même portée d'empreinte) ; chaque paire est notée une fois, dans la
  // liste du plus petit indice (3e loi de Newton au calcul des forces)
  int nbinx, nbiny, nbinz;
  double bininvx, bininvy, bininvz;
  int nextx, nexty, nextz;
  struct Offset { int di, dj, dk; };
  std::vector<Offset> stencil;      // empreinte « avant » (chemin rapide)
  std::vector<Offset> stencil_full; // empreinte complète (chemin robuste)
  bool neigh_robust = false;        // vrai si la grille est trop petite
  int nbins = 0;
  std::vector<int> abin;        // cellule (indice global) de chaque atome
  std::vector<int> aibx, aiby, aibz;  // coordonnées de cellule de chaque atome
  std::vector<int> bincount, binpos, cellatoms;
  std::vector<int> cellmark;    // dédoublon des cellules visitées par atome
  std::vector<int> neighpos;    // offset de la liste de l'atome i (CSR)
  std::vector<int> neighbors;

  // grandeurs
  double dof;      // 3N - 3
  double t_scale;  // T = somme(m v^2) * t_scale
  double p_scale;  // P = (T*dof + virial) * p_scale

  // temps
  double t_force = 0, t_neigh = 0, t_other = 0;

  void setup(const Params& p)
  {
    nx = p.nx; ny = p.ny; nz = p.nz;
    eps = p.epsilon; sigma = p.sigma;
    sigma6 = sigma * sigma * sigma * sigma * sigma * sigma;
    dt = p.dt; dtforce = 0.5 * dt;
    reneigh = p.reneigh; nstat = p.nstat; nsteps = p.nsteps;
    double rcut = p.rcut, cutneigh = p.rcut + p.skin;
    cutforcesq = rcut * rcut;
    cutneighsq = cutneigh * cutneigh;

    // boîte : natoms = 4*nx*ny*nz, densité rho = natoms / volume
    alat = std::pow(4.0 / p.rho, 1.0 / 3.0);
    xprd = nx * alat; yprd = ny * alat; zprd = nz * alat;
    halfxprd = 0.5 * xprd; halfyprd = 0.5 * yprd; halfzprd = 0.5 * zprd;

    natoms = 4 * nx * ny * nz;
    dof = natoms * 3 - 3;
    t_scale = 1.0 / dof;
    p_scale = 1.0 / 3.0 / xprd / yprd / zprd;

    x.resize(natoms * 3);
    v.resize(natoms * 3);
    f.resize(natoms * 3);

    // grille de cellules, comme miniMD : (5/6)*n mailles par direction
    nbinx = static_cast<int>(5.0 / 6.0 * nx); if (nbinx == 0) nbinx = 1;
    nbiny = static_cast<int>(5.0 / 6.0 * ny); if (nbiny == 0) nbiny = 1;
    nbinz = static_cast<int>(5.0 / 6.0 * nz); if (nbinz == 0) nbinz = 1;
    bininvx = 1.0 / (xprd / nbinx);
    bininvy = 1.0 / (yprd / nbiny);
    bininvz = 1.0 / (zprd / nbinz);

    // portée de l'empreinte, comme miniMD (FACTOR 0.999)
    double binsizex = xprd / nbinx, binsizey = yprd / nbiny, binsizez = zprd / nbinz;
    nextx = static_cast<int>(cutneigh * bininvx);
    if (nextx * binsizex < 0.999 * cutneigh) nextx++;
    nexty = static_cast<int>(cutneigh * bininvy);
    if (nexty * binsizey < 0.999 * cutneigh) nexty++;
    nextz = static_cast<int>(cutneigh * bininvz);
    if (nextz * binsizez < 0.999 * cutneigh) nextz++;

    // empreinte : toutes les cellules dont le coin le plus proche est
    // à distance < cutneigh de la cellule centrale
    auto bindist = [&](int i, int j, int k) {
      double dx = (i > 0) ? (i - 1) * binsizex : (i < 0 ? (i + 1) * binsizex : 0.0);
      double dy = (j > 0) ? (j - 1) * binsizey : (j < 0 ? (j + 1) * binsizey : 0.0);
      double dz = (k > 0) ? (k - 1) * binsizez : (k < 0 ? (k + 1) * binsizez : 0.0);
      return dx * dx + dy * dy + dz * dz;
    };
    // empreinte « avant » (comme miniMD, halfneigh+ghost_newton) : la cellule
    // centrale plus les cellules « vers l'avant » (ordre z,y,x). Chaque paire
    // de cellules distinctes n'est parcourue qu'une fois, donc chaque paire
    // d'atomes est notée une seule fois.
    stencil.push_back({0, 0, 0});
    for (int k = 0; k <= nextz; k++)
      for (int j = -nexty; j <= nexty; j++)
        for (int i = -nextx; i <= nextx; i++)
          if ((k > 0 || j > 0 || (j == 0 && i > 0)) && bindist(i, j, k) < cutneighsq)
            stencil.push_back({i, j, k});

    // empreinte complète (les deux sens), pour le chemin robuste
    for (int k = -nextz; k <= nextz; k++)
      for (int j = -nexty; j <= nexty; j++)
        for (int i = -nextx; i <= nextx; i++)
          if (bindist(i, j, k) < cutneighsq)
            stencil_full.push_back({i, j, k});

    // le chemin rapide n'est valide que si l'empreinte ne se replie pas sur
    // elle-même par périodicité (sinon une cellule serait visitée deux fois)
    neigh_robust = (2 * nextx + 1 > nbinx) || (2 * nexty + 1 > nbiny) || (2 * nextz + 1 > nbinz);

    nbins = nbinx * nbiny * nbinz;
    bincount.assign(nbins, 0);
    binpos.assign(nbins + 1, 0);
    cellatoms.assign(natoms, 0);
    cellmark.assign(nbins, 0);
    abin.assign(natoms, 0);
    aibx.assign(natoms, 0);
    aiby.assign(natoms, 0);
    aibz.assign(natoms, 0);
  }

  // --------------------------------------------- création des atomes (FCC)
  void create_atoms(double t_request)
  {
    x.assign(natoms * 3, 0.0);
    v.assign(natoms * 3, 0.0);
    int a = 0;
    for (int k = 0; k < 2 * nz; k++)
      for (int j = 0; j < 2 * ny; j++)
        for (int i = 0; i < 2 * nx; i++) {
          if ((i + j + k) % 2 != 0) continue;
          double xx = 0.5 * alat * i;
          double yy = 0.5 * alat * j;
          double zz = 0.5 * alat * k;
          // graine unique par atome, comme miniMD
          int n = k * (2 * ny) * (2 * nx) + j * (2 * nx) + i + 1;
          for (int m = 0; m < 5; m++) random_pm(&n);
          double vx = random_pm(&n);
          for (int m = 0; m < 5; m++) random_pm(&n);
          double vy = random_pm(&n);
          for (int m = 0; m < 5; m++) random_pm(&n);
          double vz = random_pm(&n);
          x[a * 3 + 0] = xx; x[a * 3 + 1] = yy; x[a * 3 + 2] = zz;
          v[a * 3 + 0] = vx; v[a * 3 + 1] = vy; v[a * 3 + 2] = vz;
          a++;
        }
    if (a != natoms) {
      fprintf(stderr, "Erreur interne : %d atomes créés au lieu de %d\n", a, natoms);
      exit(1);
    }

    // mise à zéro du mouvement du centre de masse
    double vxtot = 0, vytot = 0, vztot = 0;
    for (int i = 0; i < natoms; i++) {
      vxtot += v[i * 3 + 0];
      vytot += v[i * 3 + 1];
      vztot += v[i * 3 + 2];
    }
    vxtot /= natoms; vytot /= natoms; vztot /= natoms;
    for (int i = 0; i < natoms; i++) {
      v[i * 3 + 0] -= vxtot;
      v[i * 3 + 1] -= vytot;
      v[i * 3 + 2] -= vztot;
    }

    // recalage à la température demandée
    double tsum = 0;
    for (int i = 0; i < natoms; i++) {
      double vx = v[i * 3 + 0], vy = v[i * 3 + 1], vz = v[i * 3 + 2];
      tsum += vx * vx + vy * vy + vz * vz;
    }
    double t = tsum * t_scale;
    double factor = std::sqrt(t_request / t);
    for (int i = 0; i < natoms; i++) {
      v[i * 3 + 0] *= factor;
      v[i * 3 + 1] *= factor;
      v[i * 3 + 2] *= factor;
    }
  }

  // --------------------------------------- images périodiques (position)
  void pbc()
  {
    for (int i = 0; i < natoms; i++) {
      if (x[i * 3 + 0] < 0.0) x[i * 3 + 0] += xprd;
      if (x[i * 3 + 0] >= xprd) x[i * 3 + 0] -= xprd;
      if (x[i * 3 + 1] < 0.0) x[i * 3 + 1] += yprd;
      if (x[i * 3 + 1] >= yprd) x[i * 3 + 1] -= yprd;
      if (x[i * 3 + 2] < 0.0) x[i * 3 + 2] += zprd;
      if (x[i * 3 + 2] >= zprd) x[i * 3 + 2] -= zprd;
    }
  }

  // --------------------------------------- liste de voisins par cellules
  void build_neigh()
  {
    // 1. binage des atomes (coordonnées de cellule précalculées, sans division)
    std::fill(bincount.begin(), bincount.end(), 0);
    for (int i = 0; i < natoms; i++) {
      int ix = static_cast<int>(x[i * 3 + 0] * bininvx); if (ix >= nbinx) ix = nbinx - 1;
      int iy = static_cast<int>(x[i * 3 + 1] * bininvy); if (iy >= nbiny) iy = nbiny - 1;
      int iz = static_cast<int>(x[i * 3 + 2] * bininvz); if (iz >= nbinz) iz = nbinz - 1;
      aibx[i] = ix; aiby[i] = iy; aibz[i] = iz;
      const int b = iz * (nbiny * nbinx) + iy * nbinx + ix;
      abin[i] = b;
      bincount[b]++;
    }
    binpos[0] = 0;
    for (int b = 0; b < nbins; b++) binpos[b + 1] = binpos[b] + bincount[b];
    std::vector<int> cursor(binpos.begin(), binpos.begin() + nbins);
    for (int i = 0; i < natoms; i++) cellatoms[cursor[abin[i]]++] = i;

    // 2. recherche : chaque paire à portée est notée une fois
    struct Pair { int i, j; };
    std::vector<Pair> pairs;
    pairs.reserve(natoms * 12);
    std::vector<int> cnt(natoms, 0);
    if (!neigh_robust) {
      // chemin rapide : empreinte « avant », chaque paire de cellules est
      // visitée exactement une fois ; même cellule : j > i seulement
      for (int i = 0; i < natoms; i++) {
        const int ix = aibx[i], iy = aiby[i], iz = aibz[i];
        const double xi = x[i * 3 + 0], yi = x[i * 3 + 1], zi = x[i * 3 + 2];
        for (const Offset& o : stencil) {
          int jx = ix + o.di; if (jx < 0) jx += nbinx; else if (jx >= nbinx) jx -= nbinx;
          int jy = iy + o.dj; if (jy < 0) jy += nbiny; else if (jy >= nbiny) jy -= nbiny;
          int jz = iz + o.dk; if (jz < 0) jz += nbinz; else if (jz >= nbinz) jz -= nbinz;
          const int jb = jz * (nbiny * nbinx) + jy * nbinx + jx;
          const bool same = (jb == abin[i]);
          for (int m = binpos[jb]; m < binpos[jb + 1]; m++) {
            const int j = cellatoms[m];
            if (same && j <= i) continue;
            double dx = xi - x[j * 3 + 0];
            if (dx > halfxprd) dx -= xprd; else if (dx < -halfxprd) dx += xprd;
            double dy = yi - x[j * 3 + 1];
            if (dy > halfyprd) dy -= yprd; else if (dy < -halfyprd) dy += yprd;
            double dz = zi - x[j * 3 + 2];
            if (dz > halfzprd) dz -= zprd; else if (dz < -halfzprd) dz += zprd;
            if (dx * dx + dy * dy + dz * dz <= cutneighsq) {
              pairs.push_back({i, j});
              cnt[i]++;
            }
          }
        }
      }
    } else {
      // chemin robuste (grille petite) : empreinte complète, dédoublon des
      // cellules par marqueur, chaque paire notée dans la liste du plus petit
      // indice
      std::fill(cellmark.begin(), cellmark.end(), -1);
      for (int i = 0; i < natoms; i++) {
        const int ix = aibx[i], iy = aiby[i], iz = aibz[i];
        const double xi = x[i * 3 + 0], yi = x[i * 3 + 1], zi = x[i * 3 + 2];
        const int tag = i + 1;
        for (const Offset& o : stencil_full) {
          int jx = ix + o.di;
          while (jx < 0) jx += nbinx;
          while (jx >= nbinx) jx -= nbinx;
          int jy = iy + o.dj;
          while (jy < 0) jy += nbiny;
          while (jy >= nbiny) jy -= nbiny;
          int jz = iz + o.dk;
          while (jz < 0) jz += nbinz;
          while (jz >= nbinz) jz -= nbinz;
          const int jb = jz * (nbiny * nbinx) + jy * nbinx + jx;
          if (cellmark[jb] == tag) continue;
          cellmark[jb] = tag;
          for (int m = binpos[jb]; m < binpos[jb + 1]; m++) {
            const int j = cellatoms[m];
            if (j <= i) continue;
            double dx = xi - x[j * 3 + 0];
            if (dx > halfxprd) dx -= xprd; else if (dx < -halfxprd) dx += xprd;
            double dy = yi - x[j * 3 + 1];
            if (dy > halfyprd) dy -= yprd; else if (dy < -halfyprd) dy += yprd;
            double dz = zi - x[j * 3 + 2];
            if (dz > halfzprd) dz -= zprd; else if (dz < -halfzprd) dz += zprd;
            if (dx * dx + dy * dy + dz * dz <= cutneighsq) {
              pairs.push_back({i, j});
              cnt[i]++;
            }
          }
        }
      }
    }

    // 3. remplissage de la liste (format CSR)
    neighpos.assign(natoms + 1, 0);
    for (int i = 0; i < natoms; i++) neighpos[i + 1] = neighpos[i] + cnt[i];
    neighbors.assign(neighpos[natoms], 0);
    std::vector<int> write = neighpos;
    for (const Pair& pr : pairs) neighbors[write[pr.i]++] = pr.j;
  }

  // ------------------------------------------------------------- forces LJ
  // image minimale : dx ramenée dans [-L/2, L/2)
  void compute_force(bool evflag, double& eng, double& virial)
  {
    std::fill(f.begin(), f.end(), 0.0);
    double teng = 0, tvir = 0;
    for (int i = 0; i < natoms; i++) {
      const double xi = x[i * 3 + 0], yi = x[i * 3 + 1], zi = x[i * 3 + 2];
      double fix = 0, fiy = 0, fiz = 0;
      for (int k = neighpos[i]; k < neighpos[i + 1]; k++) {
        const int j = neighbors[k];
        double dx = xi - x[j * 3 + 0];
        double dy = yi - x[j * 3 + 1];
        double dz = zi - x[j * 3 + 2];
        if (dx > halfxprd) dx -= xprd; else if (dx < -halfxprd) dx += xprd;
        if (dy > halfyprd) dy -= yprd; else if (dy < -halfyprd) dy += yprd;
        if (dz > halfzprd) dz -= zprd; else if (dz < -halfzprd) dz += zprd;
        const double rsq = dx * dx + dy * dy + dz * dz;
        if (rsq < cutforcesq) {
          const double sr2 = 1.0 / rsq;
          const double sr6 = sr2 * sr2 * sr2 * sigma6;
          const double force = 48.0 * sr6 * (sr6 - 0.5) * sr2 * eps;
          fix += dx * force;
          fiy += dy * force;
          fiz += dz * force;
          f[j * 3 + 0] -= dx * force;
          f[j * 3 + 1] -= dy * force;
          f[j * 3 + 2] -= dz * force;
          if (evflag) {
            teng += 4.0 * sr6 * (sr6 - 1.0) * eps;
            tvir += rsq * force;
          }
        }
      }
      f[i * 3 + 0] += fix;
      f[i * 3 + 1] += fiy;
      f[i * 3 + 2] += fiz;
    }
    eng = teng;
    virial = tvir;
  }

  // ------------------------------------------------------------- intégration
  void initial_integrate()  // coup de force + dérive (1er demi-pas)
  {
    for (int i = 0; i < natoms; i++) {
      v[i * 3 + 0] += dtforce * f[i * 3 + 0];
      v[i * 3 + 1] += dtforce * f[i * 3 + 1];
      v[i * 3 + 2] += dtforce * f[i * 3 + 2];
      x[i * 3 + 0] += dt * v[i * 3 + 0];
      x[i * 3 + 1] += dt * v[i * 3 + 1];
      x[i * 3 + 2] += dt * v[i * 3 + 2];
    }
  }

  void final_integrate()  // dernier demi-pas
  {
    for (int i = 0; i < natoms; i++) {
      v[i * 3 + 0] += dtforce * f[i * 3 + 0];
      v[i * 3 + 1] += dtforce * f[i * 3 + 1];
      v[i * 3 + 2] += dtforce * f[i * 3 + 2];
    }
  }

  // ------------------------------------------------------------- grandeurs
  double temperature() const
  {
    double t = 0;
    for (int i = 0; i < natoms; i++) {
      const double vx = v[i * 3 + 0], vy = v[i * 3 + 1], vz = v[i * 3 + 2];
      t += vx * vx + vy * vy + vz * vz;
    }
    return t * t_scale;
  }

  double pressure(double t, double virial) const
  {
    return (t * dof + virial) * p_scale;
  }
};

// --------------------------------------------------------------------- main
int main(int argc, char** argv)
{
  const char* input_file = "in.param_analyse";
  int nsteps = -1, size = -1, nx = -1, ny = -1, nz = -1;

  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    if (a == "-h" || a == "--help") { usage(); return 0; }
    else if (a == "-i") { if (i + 1 >= argc) { fprintf(stderr, "Erreur : -i sans argument\n"); return 1; } input_file = argv[++i]; }
    else if (a == "-n") { if (i + 1 >= argc) { fprintf(stderr, "Erreur : -n sans argument\n"); return 1; } nsteps = std::atoi(argv[++i]); }
    else if (a == "-s") { if (i + 1 >= argc) { fprintf(stderr, "Erreur : -s sans argument\n"); return 1; } size = std::atoi(argv[++i]); }
    else if (a == "-nx") { if (i + 1 >= argc) { fprintf(stderr, "Erreur : -nx sans argument\n"); return 1; } nx = std::atoi(argv[++i]); }
    else if (a == "-ny") { if (i + 1 >= argc) { fprintf(stderr, "Erreur : -ny sans argument\n"); return 1; } ny = std::atoi(argv[++i]); }
    else if (a == "-nz") { if (i + 1 >= argc) { fprintf(stderr, "Erreur : -nz sans argument\n"); return 1; } nz = std::atoi(argv[++i]); }
    else {
      fprintf(stderr, "Erreur : option inconnue '%s'\n", a.c_str());
      usage();
      return 1;
    }
  }

  Params p;
  if (parse_input(input_file, p)) return 1;

  // les options de la ligne de commande remplacent celles du fichier
  if (nsteps > 0) p.nsteps = nsteps;
  if (size > 0) { p.nx = p.ny = p.nz = size; }
  if (nx > 0) {
    p.nx = nx;
    if (ny > 0) p.ny = ny;
    else if (size < 0) p.ny = nx;
    if (nz > 0) p.nz = nz;
    else if (size < 0) p.nz = nx;
  }

  Sim sim;
  sim.setup(p);
  sim.create_atoms(p.t_request);

  // état initial : forces, puis affichage du pas 0
  sim.build_neigh();
  double eng = 0, virial = 0;
  sim.compute_force(true, eng, virial);

  printf("# Timestep T U P Time\n");
  const double t0 = sim.temperature();
  printf("%i %e %e %e %6.3lf\n", 0, t0, eng / sim.natoms, sim.pressure(t0, virial), 0.0);

  // boucle de simulation
  using clock = std::chrono::steady_clock;
  const auto t_start = clock::now();

  for (int n = 0; n < sim.nsteps; n++) {
    sim.initial_integrate();
    sim.pbc();
    const bool reneigh_step = (sim.reneigh > 0) && ((n + 1) % sim.reneigh == 0);
    if (reneigh_step) {
      const auto tb = clock::now();
      sim.build_neigh();
      sim.t_neigh += std::chrono::duration<double>(clock::now() - tb).count();
    }
    const bool evflag = (sim.nstat > 0) && ((n + 1) % sim.nstat == 0);
    {
      const auto tb = clock::now();
      sim.compute_force(evflag, eng, virial);
      sim.t_force += std::chrono::duration<double>(clock::now() - tb).count();
    }
    sim.final_integrate();

    if (evflag) {
      const double t = sim.temperature();
      const double time = std::chrono::duration<double>(clock::now() - t_start).count();
      printf("%i %e %e %e %6.3lf\n", n + 1, t, eng / sim.natoms, sim.pressure(t, virial), time);
    }
  }

  const auto t_end = clock::now();
  const double t_total = std::chrono::duration<double>(t_end - t_start).count();

  // dernier pas (si non encore affiché) : recalcul des forces avec énergie
  sim.compute_force(true, eng, virial);
  const bool last_print = (sim.nstat == 0) || (sim.nsteps % sim.nstat != 0);
  if (last_print) {
    const double t = sim.temperature();
    const double time = std::chrono::duration<double>(t_end - t_start).count();
    printf("%i %e %e %e %6.3lf\n", sim.nsteps, t, eng / sim.natoms, sim.pressure(t, virial), time);
  }

  sim.t_other = t_total - sim.t_force - sim.t_neigh;
  const double perf = 1.0 * sim.natoms * sim.nsteps / t_total;

  printf("\n");
  printf("# Performance Summary:\n");
  printf("# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other performance perf/thread grep_string t_extra\n");
  printf("%i %i %i %i %lf %lf %lf %lf %lf %lf %lf PERF_SUMMARY %lf\n",
         1, 1, sim.nsteps, sim.natoms,
         t_total, sim.t_force, sim.t_neigh, 0.0, sim.t_other,
         perf, perf, 0.0);

  return 0;
}
