#include "md.hpp"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <fstream>
#include <sstream>
#include <string>

namespace {

void usage(const char *prog) {
  std::printf("Usage: %s [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] "
              "[-nz N] [-h]\n",
              prog);
  std::printf("\n");
  std::printf("  -i fichier  fichier d'entree (defaut: in.param_analyse)\n");
  std::printf("  -n pas      nombre de pas (remplace celui du fichier)\n");
  std::printf("  -s taille   remplace nx, ny et nz par la meme valeur\n");
  std::printf("  -nx N       nombre de mailles selon x\n");
  std::printf("  -ny N       nombre de mailles selon y\n");
  std::printf("  -nz N       nombre de mailles selon z\n");
  std::printf("  -h          affiche cette aide\n");
}

[[noreturn]] void fail(const std::string &message) {
  std::fprintf(stderr, "sosieMD: %s\n", message.c_str());
  std::exit(1);
}

bool read_required(std::ifstream &in, std::string &line, int number) {
  if (!std::getline(in, line)) {
    std::ostringstream oss;
    oss << "unexpected end of input file while reading line " << number;
    fail(oss.str());
  }
  return true;
}

template <typename T>
void get_value(std::istringstream &iss, T &value, int number,
               const char *what) {
  if (!(iss >> value)) {
    std::ostringstream oss;
    oss << "cannot read " << what << " on line " << number;
    fail(oss.str());
  }
}

void parse_input(const std::string &filename, Config &cfg) {
  std::ifstream in(filename);
  if (!in) {
    fail("cannot open input file '" + filename + "'");
  }

  std::string line;
  std::string skipped;

  read_required(in, skipped, 1);
  read_required(in, skipped, 2);

  read_required(in, line, 3);
  {
    std::istringstream iss(line);
    std::string units;
    get_value(iss, units, 3, "units");
    if (units != "lj")
      fail("unsupported units '" + units + "' (only 'lj' is supported)");
  }

  read_required(in, line, 4);
  {
    std::istringstream iss(line);
    std::string datafile;
    get_value(iss, datafile, 4, "data file");
    if (datafile != "none")
      fail("unsupported data file '" + datafile +
           "' (only 'none' is supported)");
  }

  read_required(in, line, 5);
  {
    std::istringstream iss(line);
    std::string style;
    get_value(iss, style, 5, "force style");
    if (style != "lj")
      fail("unsupported force style '" + style +
           "' (only 'lj' is supported)");
  }

  read_required(in, line, 6);
  {
    std::istringstream iss(line);
    get_value(iss, cfg.epsilon, 6, "epsilon");
    get_value(iss, cfg.sigma, 6, "sigma");
  }

  read_required(in, line, 7);
  {
    std::istringstream iss(line);
    get_value(iss, cfg.nx, 7, "nx");
    get_value(iss, cfg.ny, 7, "ny");
    get_value(iss, cfg.nz, 7, "nz");
  }

  read_required(in, line, 8);
  {
    std::istringstream iss(line);
    get_value(iss, cfg.ntimes, 8, "number of steps");
  }

  read_required(in, line, 9);
  {
    std::istringstream iss(line);
    get_value(iss, cfg.dt, 9, "timestep");
  }

  read_required(in, line, 10);
  {
    std::istringstream iss(line);
    get_value(iss, cfg.t_request, 10, "initial temperature");
  }

  read_required(in, line, 11);
  {
    std::istringstream iss(line);
    get_value(iss, cfg.rho, 11, "density");
  }

  read_required(in, line, 12);
  {
    std::istringstream iss(line);
    get_value(iss, cfg.neigh_every, 12, "neighbor frequency");
  }

  read_required(in, line, 13);
  {
    std::istringstream iss(line);
    get_value(iss, cfg.force_cut, 13, "force cutoff");
    get_value(iss, cfg.neigh_skin, 13, "neighbor skin");
  }

  read_required(in, line, 14);
  {
    std::istringstream iss(line);
    get_value(iss, cfg.thermo_nstat, 14, "thermo frequency");
  }
}

void validate(const Config &cfg) {
  if (cfg.nx <= 0 || cfg.ny <= 0 || cfg.nz <= 0)
    fail("nx, ny and nz must be positive");
  if (cfg.ntimes < 0)
    fail("the number of steps must be non-negative");
  if (cfg.neigh_every <= 0)
    fail("the reneighboring frequency must be positive");
  if (cfg.thermo_nstat < 0)
    fail("the thermo frequency must be non-negative");
  if (!(cfg.rho > 0.0))
    fail("density must be positive");
  if (!(cfg.dt > 0.0))
    fail("timestep must be positive");
  if (!(cfg.sigma > 0.0))
    fail("sigma must be positive");
  if (!(cfg.force_cut > 0.0))
    fail("force cutoff must be positive");
  if (!(cfg.force_cut + cfg.neigh_skin > 0.0))
    fail("neighbor cutoff must be positive");
}

} // namespace

int main(int argc, char **argv) {
  Config cfg;
  std::string input_file = "in.param_analyse";

  bool set_n = false, set_s = false;
  bool set_nx = false, set_ny = false, set_nz = false;
  int val_n = 0, val_s = 0, val_nx = 0, val_ny = 0, val_nz = 0;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    auto need_value = [&](const char *opt) -> std::string {
      if (i + 1 >= argc)
        fail(std::string("missing value for option ") + opt);
      return argv[++i];
    };
    auto to_int = [&](const std::string &text, const char *opt) -> int {
      char *end = nullptr;
      errno = 0;
      long v = std::strtol(text.c_str(), &end, 10);
      if (errno != 0 || end == text.c_str() || *end != '\0')
        fail(std::string("invalid integer for option ") + opt + ": " + text);
      return static_cast<int>(v);
    };

    if (arg == "-h" || arg == "--help") {
      usage(argv[0]);
      return 0;
    } else if (arg == "-i") {
      input_file = need_value("-i");
    } else if (arg == "-n") {
      val_n = to_int(need_value("-n"), "-n");
      set_n = true;
    } else if (arg == "-s") {
      val_s = to_int(need_value("-s"), "-s");
      set_s = true;
    } else if (arg == "-nx") {
      val_nx = to_int(need_value("-nx"), "-nx");
      set_nx = true;
    } else if (arg == "-ny") {
      val_ny = to_int(need_value("-ny"), "-ny");
      set_ny = true;
    } else if (arg == "-nz") {
      val_nz = to_int(need_value("-nz"), "-nz");
      set_nz = true;
    } else {
      fail("unknown option '" + arg + "'");
    }
  }

  parse_input(input_file, cfg);

  if (set_n)
    cfg.ntimes = val_n;
  if (set_s) {
    cfg.nx = val_s;
    cfg.ny = val_s;
    cfg.nz = val_s;
  }
  if (set_nx)
    cfg.nx = val_nx;
  if (set_ny)
    cfg.ny = val_ny;
  if (set_nz)
    cfg.nz = val_nz;
  if (!set_s && set_nx && !set_ny && !set_nz) {
    cfg.ny = cfg.nx;
    cfg.nz = cfg.nx;
  }

  validate(cfg);

  try {
    Simulation sim(cfg);
    sim.setup();
    sim.run();
  } catch (const std::exception &e) {
    fail(std::string("runtime error: ") + e.what());
  }

  return 0;
}
