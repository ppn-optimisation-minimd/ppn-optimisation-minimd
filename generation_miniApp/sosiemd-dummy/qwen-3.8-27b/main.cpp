// main.cpp — sosieMD entry point: args, input, simulation loop, output.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "Simulation.h"

namespace {

void printUsage(const char* prog) {
    std::fprintf(stderr,
                 "Usage: %s [-i file] [-n steps] [-s size] [-nx N] [-ny N] [-nz N] [-h]\n"
                 "\n"
                 "  -i file   input file (default: in.param_analyse)\n"
                 "  -n steps  number of steps (overrides the input file)\n"
                 "  -s size   set nx = ny = nz = size\n"
                 "  -nx N     set nx (takes precedence over -s)\n"
                 "  -ny N     set ny (takes precedence over -s)\n"
                 "  -nz N     set nz (takes precedence over -s)\n"
                 "  -h        show this help and exit\n",
                 prog);
}

// Read the input file into Params. The first two lines are ignored; each
// following line contributes its leading values (a trailing comment is ok).
bool readInput(const std::string& infile, Params& p, std::string& err) {
    std::ifstream in(infile);
    if (!in) {
        err = "cannot open input file '" + infile + "'";
        return false;
    }
    std::string line;
    std::getline(in, line);  // line 1 (ignored)
    std::getline(in, line);  // line 2 (ignored)

    auto tokens = [&]() -> std::vector<std::string> {
        std::vector<std::string> tok;
        std::getline(in, line);
        std::istringstream iss(line);
        std::string t;
        while (iss >> t) tok.push_back(t);
        return tok;
    };
    auto need = [&](const std::vector<std::string>& t, size_t n, const char* what) -> bool {
        if (t.size() < n) {
            err = std::string("missing value(s) for ") + what;
            return false;
        }
        return true;
    };

    std::vector<std::string> t;
    // 1. units
    t = tokens();
    if (!need(t, 1, "units")) return false;
    p.units = t[0];
    if (p.units != "lj") {
        err = "unsupported units '" + p.units + "' (only 'lj' is supported)";
        return false;
    }
    // 2. data file
    t = tokens();
    if (!need(t, 1, "data file")) return false;
    p.datafile = t[0];
    if (p.datafile != "none") {
        err = "unsupported data file '" + p.datafile + "' (only 'none' is supported)";
        return false;
    }
    // 3. force style
    t = tokens();
    if (!need(t, 1, "force style")) return false;
    p.forcestyle = t[0];
    if (p.forcestyle != "lj") {
        err = "unsupported force style '" + p.forcestyle + "' (only 'lj' is supported)";
        return false;
    }
    // 4. epsilon sigma
    t = tokens();
    if (!need(t, 2, "LJ parameters (epsilon sigma)")) return false;
    p.epsilon = std::stod(t[0]);
    p.sigma = std::stod(t[1]);
    // 5. nx ny nz
    t = tokens();
    if (!need(t, 3, "nx ny nz")) return false;
    p.nx = std::stoi(t[0]);
    p.ny = std::stoi(t[1]);
    p.nz = std::stoi(t[2]);
    // 6. nsteps
    t = tokens();
    if (!need(t, 1, "number of steps")) return false;
    p.nsteps = std::stoi(t[0]);
    // 7. dt
    t = tokens();
    if (!need(t, 1, "timestep size")) return false;
    p.dt = std::stod(t[0]);
    // 8. initial temperature
    t = tokens();
    if (!need(t, 1, "initial temperature")) return false;
    p.T0 = std::stod(t[0]);
    // 9. density
    t = tokens();
    if (!need(t, 1, "density")) return false;
    p.density = std::stod(t[0]);
    // 10. K (reneighboring period)
    t = tokens();
    if (!need(t, 1, "reneighboring period K")) return false;
    p.K = std::stoi(t[0]);
    // 11. rc skin
    t = tokens();
    if (!need(t, 2, "force cutoff and skin (rc skin)")) return false;
    p.rc = std::stod(t[0]);
    p.skin = std::stod(t[1]);
    // 12. A (thermo period)
    t = tokens();
    if (!need(t, 1, "thermo period A")) return false;
    p.A = std::stoi(t[0]);
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    std::string infile = "in.param_analyse";
    int nsteps_ovr = -1;
    int s_ovr = -1, nx_ovr = -1, ny_ovr = -1, nz_ovr = -1;
    bool has_s = false, has_nx = false, has_ny = false, has_nz = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto value = [&](const char* name) -> int {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "Error: option %s requires a value\n", name);
                std::exit(1);
            }
            return std::atoi(argv[++i]);
        };
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if (arg == "-i") {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "Error: option -i requires a value\n");
                return 1;
            }
            infile = argv[++i];
        } else if (arg == "-n") {
            nsteps_ovr = value("-n");
        } else if (arg == "-s") {
            s_ovr = value("-s");
            has_s = true;
        } else if (arg == "-nx") {
            nx_ovr = value("-nx");
            has_nx = true;
        } else if (arg == "-ny") {
            ny_ovr = value("-ny");
            has_ny = true;
        } else if (arg == "-nz") {
            nz_ovr = value("-nz");
            has_nz = true;
        } else {
            std::fprintf(stderr, "Error: unknown option '%s'\n", arg.c_str());
            printUsage(argv[0]);
            return 1;
        }
    }

    Params p;
    std::string err;
    if (!readInput(infile, p, err)) {
        std::fprintf(stderr, "Error: %s\n", err.c_str());
        return 1;
    }

    // Command-line overrides.
    if (nsteps_ovr >= 0) p.nsteps = nsteps_ovr;
    if (has_s) p.nx = p.ny = p.nz = s_ovr;
    if (has_nx) p.nx = nx_ovr;
    if (has_ny) p.ny = ny_ovr;
    if (has_nz) p.nz = nz_ovr;
    if (!has_s && has_nx && !has_ny && !has_nz) p.ny = p.nz = p.nx;

    // Basic sanity checks.
    if (p.nx <= 0 || p.ny <= 0 || p.nz <= 0 || p.nsteps < 0 || p.density <= 0 ||
        p.dt <= 0 || p.rc <= 0) {
        std::fprintf(stderr, "Error: invalid parameters\n");
        return 1;
    }

    Simulation sim(p);
    sim.initialize();  // not counted in the simulation-loop time

    std::printf("# Timestep T U P Time\n");

    const auto t_loop_start = std::chrono::steady_clock::now();

    // Step 0: build the list, compute forces, print.
    sim.buildNeighborList();
    sim.computeForces();
    std::printf("%i %e %e %e %6.3lf\n", 0, sim.temperature(), sim.energyPerAtom(),
                sim.pressure(), 0.0);

    for (int step = 1; step <= p.nsteps; ++step) {
        sim.kickHalf();
        sim.drift();
        if (p.K > 0 && step % p.K == 0) sim.buildNeighborList();
        sim.computeForces();
        sim.kickHalf();

        bool show;
        if (p.A == 0)
            show = (step == p.nsteps);
        else
            show = (step % p.A == 0) || (step == p.nsteps);
        if (show) {
            const auto now = std::chrono::steady_clock::now();
            const double elapsed =
                std::chrono::duration<double>(now - t_loop_start).count();
            std::printf("%i %e %e %e %6.3lf\n", step, sim.temperature(),
                        sim.energyPerAtom(), sim.pressure(), elapsed);
        }
    }

    const auto t_loop_end = std::chrono::steady_clock::now();
    const double t_total =
        std::chrono::duration<double>(t_loop_end - t_loop_start).count();
    const double t_force = sim.tForce();
    const double t_neigh = sim.tNeigh();
    const double t_comm = 0.0;
    const double t_other = t_total - t_force - t_neigh - t_comm;
    const double perf = (double)sim.natoms() * (double)p.nsteps / t_total;

    std::printf("# Performance Summary:\n");
    std::printf(
        "# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm "
        "t_other performance perf/thread grep_string t_extra\n");
    std::printf("%d %d %d %d %e %e %e %e %e %e %e %s %d\n", 1, 1, p.nsteps,
                sim.natoms(), t_total, t_force, t_neigh, t_comm, t_other, perf,
                perf, "PERF_SUMMARY", 0);

    return 0;
}
