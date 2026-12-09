#include "params.hpp"

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>

void fail(const std::string& msg) {
  std::fflush(stdout);
  std::fprintf(stderr, "sosieMD : erreur : %s\n", msg.c_str());
  std::exit(1);
}

static const char* const usage =
    "Usage : ./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]\n"
    "Dynamique moléculaire Lennard-Jones (cas LJ de miniMD), un seul processus et un seul thread.\n"
    "  -i fichier  fichier d'entrée au format miniMD (défaut : in.param_analyse)\n"
    "  -n pas      nombre de pas (remplace celui du fichier)\n"
    "  -s taille   nombre de mailles dans chaque direction (nx = ny = nz)\n"
    "  -nx/-ny/-nz nombre de mailles dans une direction (l'emporte sur -s ;\n"
    "              sans -s, -nx donne aussi sa valeur à ny et nz non précisés)\n"
    "  -h          cette aide\n";

static int to_int(const std::string& text, const std::string& opt, int min) {
  std::size_t used = 0;
  long value = 0;
  try {
    value = std::stol(text, &used);
  } catch (...) {
    used = 0;
  }
  if (used == 0 || used != text.size() || value < min || value > INT_MAX)
    fail("valeur invalide pour " + opt + " : '" + text + "' (entier >= " + std::to_string(min) + " attendu)");
  return static_cast<int>(value);
}

// Lignes 3 à 14 du fichier ; chaque ligne peut finir par un commentaire libre.
static void read_input_file(Params& p) {
  std::ifstream file(p.input);
  if (!file) fail("impossible de lire le fichier d'entrée '" + p.input + "'");
  std::vector<std::string> lines;
  for (std::string line; std::getline(file, line);) lines.push_back(line);
  if (file.bad() || (lines.empty() && !file.eof())) fail("impossible de lire le fichier d'entrée '" + p.input + "'");
  if (lines.size() < 14) fail("fichier d'entrée '" + p.input + "' incomplet (14 lignes attendues)");

  // Lit les valeurs de la ligne `num` (numérotée à partir de 1 dans le fichier).
  auto values = [&](int num, const char* what, auto&... out) {
    std::istringstream line(lines[num - 1]);
    if (!(line >> ... >> out))
      fail(p.input + ", ligne " + std::to_string(num) + " : lecture impossible (" + what + ")");
  };
  auto keyword = [&](int num, const char* what, const char* expected) {
    std::string word;
    values(num, what, word);
    if (word != expected)
      fail(p.input + ", ligne " + std::to_string(num) + " : " + what + " '" + word +
           "' non géré (seul '" + expected + "' est accepté)");
  };
  keyword(3, "unités", "lj");
  keyword(4, "fichier de données", "none");
  keyword(5, "type de force", "lj");
  values(6, "epsilon sigma", p.epsilon, p.sigma);
  values(7, "nx ny nz", p.nx, p.ny, p.nz);
  values(8, "nombre de pas", p.nsteps);
  values(9, "pas de temps", p.dt);
  values(10, "température initiale", p.temperature);
  values(11, "densité", p.density);
  values(12, "fréquence des voisins", p.neigh_every);
  values(13, "rayon de coupure et peau", p.cutforce, p.skin);
  values(14, "fréquence d'affichage", p.thermo_every);
}

static void check(const Params& p) {
  auto require = [](bool ok, const char* msg) {
    if (!ok) fail(msg);
  };
  require(p.nx > 0 && p.ny > 0 && p.nz > 0, "nx, ny et nz doivent être positifs");
  // Les graines du générateur aléatoire (indices des sites du réseau) doivent tenir dans un int.
  require(8LL * p.nx * p.ny * p.nz < INT_MAX, "système trop grand");
  require(p.nsteps >= 0, "le nombre de pas doit être positif ou nul");
  require(p.dt > 0, "le pas de temps doit être positif");
  require(p.temperature >= 0, "la température initiale doit être positive ou nulle");
  require(p.density > 0, "la densité doit être positive");
  require(p.sigma > 0, "sigma doit être positif");
  require(p.neigh_every > 0, "K (reconstruction des voisins) doit être au moins 1");
  require(p.cutforce > 0 && p.skin >= 0, "rayon de coupure > 0 et peau >= 0 attendus");
  require(p.thermo_every >= 0, "A (fréquence d'affichage) doit être positif ou nul");
}

Params read_params(int argc, char** argv) {
  Params p;
  int steps = -1, size = -1, nx = -1, ny = -1, nz = -1;  // -1 : option absente
  const std::map<std::string, std::pair<int*, int>> int_options = {
      {"-n", {&steps, 0}}, {"-s", {&size, 1}}, {"-nx", {&nx, 1}}, {"-ny", {&ny, 1}}, {"-nz", {&nz, 1}}};

  for (int a = 1; a < argc; ++a) {
    const std::string opt = argv[a];
    if (opt == "-h") {
      std::fputs(usage, stdout);
      std::exit(0);
    }
    const auto it = int_options.find(opt);
    if (opt != "-i" && it == int_options.end()) fail("option inconnue '" + opt + "' (voir -h)");
    if (a + 1 == argc) fail("valeur manquante après " + opt);
    const std::string value = argv[++a];
    if (opt == "-i")
      p.input = value;
    else
      *it->second.first = to_int(value, opt, it->second.second);
  }

  read_input_file(p);
  if (steps >= 0) p.nsteps = steps;
  if (size > 0) p.nx = p.ny = p.nz = size;
  if (nx > 0) {
    p.nx = nx;
    if (size < 0) p.ny = p.nz = nx;
  }
  if (ny > 0) p.ny = ny;
  if (nz > 0) p.nz = nz;
  check(p);
  return p;
}
