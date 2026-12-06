#include "params.hpp"

#include <climits>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {

[[noreturn]] void fail(const std::string& msg) { throw std::runtime_error(msg); }

// Conversions strictes : le texte entier doit être un nombre.
long long to_integer(const std::string& s, const std::string& what) {
  std::size_t used = 0;
  long long value = 0;
  try {
    value = std::stoll(s, &used);
  } catch (const std::exception&) {
    used = 0;
  }
  if (used == 0 || used != s.size()) fail(what + " : entier attendu, lu « " + s + " »");
  return value;
}

// Seuls chiffres, signe, point et exposant sont admis : « nan » et « inf » sont refusés
// ici, car -Ofast (-ffinite-math-only) peut supprimer les tests sur NaN plus loin.
double to_real(const std::string& s, const std::string& what) {
  if (s.find_first_not_of("0123456789+-.eE") != std::string::npos)
    fail(what + " : nombre attendu, lu « " + s + " »");
  std::size_t used = 0;
  double value = 0.0;
  try {
    value = std::stod(s, &used);
  } catch (const std::exception&) {
    used = 0;
  }
  if (used == 0 || used != s.size()) fail(what + " : nombre attendu, lu « " + s + " »");
  return value;
}

int to_int(const std::string& s, const std::string& what, int min_value) {
  const long long v = to_integer(s, what);
  if (v < min_value || v > INT_MAX)
    fail(what + " : valeur hors limites (" + s + ", minimum " + std::to_string(min_value) + ")");
  return static_cast<int>(v);
}

// Lit une ligne du fichier d'entrée et en extrait les `count` premiers mots ;
// le reste de la ligne est un commentaire libre.
class LineReader {
 public:
  LineReader(std::istream& in, const std::string& file) : in_(in), file_(file) {}

  std::vector<std::string> next(int count, const std::string& what) {
    std::string line;
    if (!std::getline(in_, line)) {
      if (line_no_ == 0) fail(file_ + " : fichier vide ou illisible");
      fail(file_ + " : fin de fichier avant « " + what + " »");
    }
    ++line_no_;
    std::istringstream words(line);
    std::vector<std::string> values(count);
    for (auto& v : values)
      if (!(words >> v)) fail(where() + "« " + what + " » attendu");
    return values;
  }

  std::string where() const { return file_ + ", ligne " + std::to_string(line_no_) + " : "; }

 private:
  std::istream& in_;
  std::string file_;
  int line_no_ = 0;
};

void read_input_file(Params& p) {
  std::ifstream in(p.input_file);
  if (!in) fail("impossible de lire le fichier d'entrée « " + p.input_file + " »");
  LineReader r(in, p.input_file);

  r.next(0, "ligne de titre");
  r.next(0, "ligne ignorée");

  auto keyword = [&](const std::string& what, const std::string& supported) {
    const std::string word = r.next(1, what)[0];
    if (word != supported)
      fail(r.where() + what + " : « " + word + " » n'est pas géré (seul « " + supported + " » l'est)");
  };
  auto real = [&](const std::string& s, const std::string& what) { return to_real(s, r.where() + what); };
  auto integer = [&](const std::string& s, const std::string& what, int min_value) {
    return to_int(s, r.where() + what, min_value);
  };

  keyword("unités", "lj");
  keyword("fichier de données", "none");
  keyword("type de force", "lj");

  auto w = r.next(2, "epsilon sigma");
  p.epsilon = real(w[0], "epsilon");
  p.sigma = real(w[1], "sigma");

  w = r.next(3, "nx ny nz");
  p.nx = integer(w[0], "nx", 1);
  p.ny = integer(w[1], "ny", 1);
  p.nz = integer(w[2], "nz", 1);

  p.nsteps = integer(r.next(1, "nombre de pas")[0], "nombre de pas", 0);
  p.dt = real(r.next(1, "pas de temps")[0], "pas de temps");
  p.temperature = real(r.next(1, "température")[0], "température");
  p.density = real(r.next(1, "densité")[0], "densité");
  p.neigh_every = integer(r.next(1, "K")[0], "K (reconstruction des voisins)", 1);

  w = r.next(2, "rayon de coupure et peau");
  p.cutoff = real(w[0], "rayon de coupure");
  p.skin = real(w[1], "peau");

  p.thermo_every = integer(r.next(1, "A")[0], "A (fréquence d'affichage)", 0);
}

void check_values(const Params& p) {
  auto require = [](bool ok, const std::string& msg) {
    if (!ok) fail(msg);
  };
  require(p.epsilon > 0.0 && p.sigma > 0.0, "epsilon et sigma doivent être > 0");
  require(p.dt > 0.0, "le pas de temps doit être > 0");
  require(p.temperature >= 0.0, "la température doit être >= 0");
  require(p.density > 0.0, "la densité doit être > 0");
  require(p.cutoff > 0.0, "le rayon de coupure doit être > 0");
  require(p.skin >= 0.0, "la peau doit être >= 0");
  // Les fantômes s'ajoutent aux atomes réels : on garde une large marge sous INT_MAX.
  require(p.natoms() <= INT_MAX / 4, "système trop grand (" + std::to_string(p.natoms()) + " atomes)");
}

}  // namespace

void print_usage(std::ostream& out) {
  out << "Usage : sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]\n"
         "  -i fichier  fichier d'entrée (défaut : in.param_analyse)\n"
         "  -n pas      nombre de pas (remplace celui du fichier)\n"
         "  -s taille   nx = ny = nz = taille\n"
         "  -nx N       mailles selon x (l'emporte sur -s ; seul et sans -s : ny = nz = N)\n"
         "  -ny N       mailles selon y (l'emporte sur -s)\n"
         "  -nz N       mailles selon z (l'emporte sur -s)\n"
         "  -h          affiche cette aide\n";
}

bool parse_params(int argc, char** argv, Params& p) {
  int steps = -1, size = 0, nx = 0, ny = 0, nz = 0;  // 0 ou -1 : option absente

  for (int i = 1; i < argc; ++i) {
    const std::string opt = argv[i];
    auto value = [&]() -> std::string {
      if (i + 1 >= argc) fail("option " + opt + " : valeur manquante");
      return argv[++i];
    };
    if (opt == "-h") {
      print_usage(std::cout);
      return false;
    } else if (opt == "-i") {
      p.input_file = value();
    } else if (opt == "-n") {
      steps = to_int(value(), "option -n", 0);
    } else if (opt == "-s") {
      size = to_int(value(), "option -s", 1);
    } else if (opt == "-nx") {
      nx = to_int(value(), "option -nx", 1);
    } else if (opt == "-ny") {
      ny = to_int(value(), "option -ny", 1);
    } else if (opt == "-nz") {
      nz = to_int(value(), "option -nz", 1);
    } else {
      fail("option inconnue « " + opt + " » (voir sosieMD -h)");
    }
  }

  read_input_file(p);

  if (steps >= 0) p.nsteps = steps;
  if (size > 0) p.nx = p.ny = p.nz = size;
  if (nx > 0) p.nx = nx;
  if (ny > 0) p.ny = ny;
  if (nz > 0) p.nz = nz;
  if (size == 0 && nx > 0 && ny == 0 && nz == 0) p.ny = p.nz = nx;

  check_values(p);
  return true;
}
