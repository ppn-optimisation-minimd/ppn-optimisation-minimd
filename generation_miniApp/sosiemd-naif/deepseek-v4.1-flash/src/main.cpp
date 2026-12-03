#include "config.hpp"
#include "simulation.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

namespace {

struct CommandLine {
    bool has_steps = false;
    long long steps = 0;
    bool has_size = false;
    int size = 0;
    bool has_nx = false;
    int nx = 0;
    bool has_ny = false;
    int ny = 0;
    bool has_nz = false;
    int nz = 0;
};

void printUsage(const char* program) {
    std::cout
        << "Usage: " << program << " [-i file] [-n steps] [-s size]"
        << " [-nx N] [-ny N] [-nz N] [-h]\n";
}

[[noreturn]] void commandLineError(const std::string& message) {
    std::cerr << "error: " << message << '\n';
    std::exit(1);
}

long long parseInteger(const std::string& text, const std::string& option) {
    try {
        std::size_t used = 0;
        const long long value = std::stoll(text, &used);
        if (used != text.size()) {
            commandLineError("invalid integer for " + option + ": '" + text + "'");
        }
        return value;
    } catch (const std::exception&) {
        commandLineError("invalid integer for " + option + ": '" + text + "'");
    }
}

CommandLine parseCommandLine(int argc, char** argv, std::string& input_path, bool& help) {
    CommandLine options;
    help = false;
    input_path = "in.param_analyse";

    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];
        if (option == "-h") {
            help = true;
        } else if (option == "-i" || option == "-n" || option == "-s" ||
                   option == "-nx" || option == "-ny" || option == "-nz") {
            if (i + 1 >= argc) {
                commandLineError("missing value after " + option);
            }
            const std::string value = argv[++i];
            if (option == "-i") {
                input_path = value;
            } else if (option == "-n") {
                options.has_steps = true;
                options.steps = parseInteger(value, option);
                if (options.steps < 0) {
                    commandLineError("the number of steps must be non-negative");
                }
            } else if (option == "-s") {
                options.has_size = true;
                options.size = static_cast<int>(parseInteger(value, option));
                if (options.size <= 0) {
                    commandLineError("the size must be positive");
                }
            } else if (option == "-nx") {
                options.has_nx = true;
                options.nx = static_cast<int>(parseInteger(value, option));
                if (options.nx <= 0) {
                    commandLineError("nx must be positive");
                }
            } else if (option == "-ny") {
                options.has_ny = true;
                options.ny = static_cast<int>(parseInteger(value, option));
                if (options.ny <= 0) {
                    commandLineError("ny must be positive");
                }
            } else {
                options.has_nz = true;
                options.nz = static_cast<int>(parseInteger(value, option));
                if (options.nz <= 0) {
                    commandLineError("nz must be positive");
                }
            }
        } else {
            commandLineError("unknown option '" + option + "'");
        }
    }

    return options;
}

void printStep(long long step, const Simulation& simulation, double potential,
               double virial, double dt) {
    const std::size_t atoms = simulation.atomCount();
    const double kinetic = simulation.kineticSum();
    const double temperature = kinetic / static_cast<double>(3 * atoms - 3);
    const double energy = potential / static_cast<double>(atoms);
    const double pressure =
        (kinetic + virial) / (3.0 * simulation.volume());
    std::printf("%i %e %e %e %6.3lf\n", static_cast<int>(step), temperature, energy,
                pressure, static_cast<double>(step) * dt);
}

} // namespace

int main(int argc, char** argv) {
    std::string input_path;
    bool help = false;
    const CommandLine options = parseCommandLine(argc, argv, input_path, help);
    if (help) {
        printUsage(argv[0]);
        return 0;
    }

    Config config;
    try {
        config = parseConfigFile(input_path);
        config.input_path = input_path;
    } catch (const ConfigError& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }

    if (options.has_size) {
        config.nx = options.size;
        config.ny = options.size;
        config.nz = options.size;
    }
    if (options.has_nx) {
        config.nx = options.nx;
    }
    if (options.has_ny) {
        config.ny = options.ny;
    }
    if (options.has_nz) {
        config.nz = options.nz;
    }
    if (!options.has_size) {
        const int specified = static_cast<int>(options.has_nx) +
                              static_cast<int>(options.has_ny) +
                              static_cast<int>(options.has_nz);
        if (specified == 1) {
            const int size = options.has_nx ? options.nx
                             : options.has_ny ? options.ny
                                              : options.nz;
            config.nx = size;
            config.ny = size;
            config.nz = size;
        }
    }
    if (options.has_steps) {
        config.nsteps = options.steps;
    }

    try {
        Simulation simulation(config);
        simulation.initialize();
        double potential = 0.0;
        double virial = 0.0;
        simulation.computeForces(potential, virial);

        std::printf("# Timestep T U P Time\n");
        printStep(0, simulation, potential, virial, config.dt);

        using Clock = std::chrono::steady_clock;
        double time_force = 0.0;
        double time_neighbor = 0.0;
        const auto loop_start = Clock::now();

        for (long long step = 1; step <= config.nsteps; ++step) {
            simulation.velocityKick(0.5 * config.dt);
            simulation.advancePositions(config.dt);

            if (step % config.neighbor_interval == 0) {
                const auto start = Clock::now();
                simulation.wrapPositions();
                simulation.buildNeighborList();
                const auto end = Clock::now();
                time_neighbor +=
                    std::chrono::duration<double>(end - start).count();
            }

            const auto force_start = Clock::now();
            simulation.computeForces(potential, virial);
            const auto force_end = Clock::now();
            time_force +=
                std::chrono::duration<double>(force_end - force_start).count();

            simulation.velocityKick(0.5 * config.dt);

            if (config.output_interval > 0 &&
                step % config.output_interval == 0) {
                printStep(step, simulation, potential, virial, config.dt);
            }
        }

        if (config.nsteps > 0 &&
            (config.output_interval == 0 ||
             config.nsteps % config.output_interval != 0)) {
            printStep(config.nsteps, simulation, potential, virial, config.dt);
        }

        const auto loop_end = Clock::now();
        const double time_total =
            std::chrono::duration<double>(loop_end - loop_start).count();
        const double time_comm = 0.0;
        double time_other = time_total - time_force - time_neighbor - time_comm;
        if (time_other < 0.0) {
            time_other = 0.0;
        }
        const double performance =
            time_total > 0.0
                ? static_cast<double>(simulation.atomCount()) *
                      static_cast<double>(config.nsteps) / time_total
                : 0.0;

        std::printf("# Performance Summary:\n");
        std::printf("# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh "
                    "t_comm t_other performance perf/thread grep_string t_extra\n");
        std::printf("1 1 %lld %zu %.6f %.6f %.6f %.6f %.6f %.6f %.6f "
                    "PERF_SUMMARY %.6f\n",
                    config.nsteps, simulation.atomCount(), time_total, time_force,
                    time_neighbor, time_comm, time_other, performance, performance,
                    0.0);
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
