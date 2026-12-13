// sosieMD : dynamique moléculaire de Lennard-Jones.
#include "force.hpp"
#include "neighbor.hpp"
#include "parameters.hpp"
#include "system.hpp"

#include <chrono>
#include <cstdio>
#include <exception>
#include <new>

namespace {

double now() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

// Durées en secondes, cumulées sur la boucle de simulation.
struct Timings {
    double total = 0, force = 0, neighbor = 0;
};

// Première moitié d'un pas : demi-mise à jour des vitesses, puis positions.
// C'est la dernière lecture des forces avant leur nouveau calcul : elles sont
// remises à zéro au passage (le calcul des forces les attend nulles).
void advancePositions(System& system, double dt) {
    for (int i = 0; i < system.size(); ++i) {
        system.v[i] += (0.5 * dt) * system.f[i];
        system.x[i] += dt * system.v[i];
        system.f[i] = Vec3{};
    }
}

// Seconde moitié : fin de la mise à jour des vitesses.
void advanceVelocities(System& system, double dt) {
    for (int i = 0; i < system.size(); ++i) system.v[i] += (0.5 * dt) * system.f[i];
}

void printState(int step, const System& system, const PairSums& sums, double time) {
    const double sumV2 = sumVelocitySquared(system);
    const double temperature = sumV2 / system.degreesOfFreedom();
    const double energy = sums.energy / system.size();
    const double pressure = (sumV2 + sums.virial) / (3.0 * system.volume());
    std::printf("%i %e %e %e %6.3lf\n", step, temperature, energy, pressure, time);
    std::fflush(stdout);
}

void printSummary(int steps, int atoms, const Timings& t) {
    const double other = t.total - t.force - t.neighbor;
    const double performance = t.total > 0 ? static_cast<double>(atoms) * steps / t.total : 0.0;
    std::printf("# Performance Summary:\n"
                "# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other"
                " performance perf/thread grep_string t_extra\n"
                "1 1 %i %i %lf %lf %lf %lf %lf %lf %lf PERF_SUMMARY %lf\n",
                steps, atoms, t.total, t.force, t.neighbor, 0.0, other, performance, performance, 0.0);
}

bool isPrintStep(int step, const Parameters& p) {
    return step == p.steps || (p.printInterval > 0 && step % p.printInterval == 0);
}

Timings simulate(System& system, NeighborList& list, const LennardJones& potential, const Parameters& p) {
    Timings timings;
    const double start = now();
    for (int step = 1; step <= p.steps; ++step) {
        // Aux pas suivants, la première moitié est faite à la fin du pas précédent.
        if (step == 1) advancePositions(system, p.dt);

        if (step % p.rebuildInterval == 0) {
            const double before = now();
            list.build(system);
            timings.neighbor += now() - before;
        }

        // Pas non affiché : les forces, puis, atome par atome, la fin de ce pas et
        // la première moitié du suivant (computeForcesAndAdvance). Pas affiché :
        // l'affichage demande l'énergie, le viriel et les vitesses à la fin du pas.
        const bool print = isPrintStep(step, p);
        PairSums sums;
        const double before = now();
        if (print)
            sums = computeForcesAndSums(system, list, potential);
        else
            computeForcesAndAdvance(system, list, potential, p.dt);
        timings.force += now() - before;

        if (print) {
            advanceVelocities(system, p.dt);
            printState(step, system, sums, now() - start);
            if (step < p.steps) advancePositions(system, p.dt);
        }
    }
    timings.total = now() - start;
    return timings;
}

void run(const Parameters& p) {
    System system = createSystem(p);
    NeighborList list(p.cutoff + p.skin);
    const LennardJones potential(p.epsilon, p.sigma, p.cutoff);

    std::printf("# sosieMD : %i atomes, boite %g x %g x %g, %i pas\n", system.size(), system.box.x, system.box.y,
                system.box.z, p.steps);
    list.build(system);
    const PairSums sums = computeForcesAndSums(system, list, potential);

    std::printf("# Timestep T U P Time\n");
    printState(0, system, sums, 0.0);
    const Timings timings = simulate(system, list, potential, p);
    printSummary(p.steps, system.size(), timings);
}

}  // namespace

int main(int argc, char** argv) {
    try {
        Parameters params;
        if (readParameters(argc, argv, params)) run(params);
        return 0;
    } catch (const std::bad_alloc&) {
        std::fprintf(stderr, "sosieMD : erreur : mémoire insuffisante\n");
    } catch (const std::exception& error) {
        std::fprintf(stderr, "sosieMD : erreur : %s\n", error.what());
    }
    return 1;
}
