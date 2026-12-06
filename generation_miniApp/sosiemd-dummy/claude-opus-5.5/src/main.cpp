// sosieMD : dynamique moléculaire Lennard-Jones séquentielle (voir README.md).
#include <cstdio>
#include <exception>

#include "params.hpp"
#include "simulation.hpp"

int main(int argc, char** argv) {
  try {
    Params params;
    if (!parse_params(argc, argv, params)) return 0;  // aide affichée
    Simulation simulation(params);
    simulation.run(stdout);
  } catch (const std::exception& e) {
    std::fflush(stdout);
    std::fprintf(stderr, "sosieMD : erreur : %s\n", e.what());
    return 1;
  }
  return 0;
}
