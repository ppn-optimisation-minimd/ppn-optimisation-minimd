// Banc d'essai de la boucle de forces (diagnostic, hors dépôt).
// usage : banc <s> <pas_de_dynamique> <evaluations> [sums]
// Crée le système du cas du groupe (in.param_analyse) de taille s, fait évoluer
// la dynamique <pas> pas (liste refaite tous les 20 pas) pour atteindre l'état
// liquide du cas long, refait la liste, puis chronomètre <evaluations> appels
// de computeForces (f remis à zéro entre deux appels, hors chronométrage).
#include "force.hpp"
#include "neighbor.hpp"
#include "parameters.hpp"
#include "system.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

static double now() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

int main(int argc, char** argv) {
    const int s = argc > 1 ? std::atoi(argv[1]) : 100;
    const int warm = argc > 2 ? std::atoi(argv[2]) : 20;
    const int evals = argc > 3 ? std::atoi(argv[3]) : 20;
    const bool sums = argc > 4 && argv[4][0] == 's';
    Parameters p{1.0, 1.0, s, s, s, warm, 0.005, 1.44, 0.8442, 20, 2.5, 0.3, 100};
    System sys = createSystem(p);
    NeighborList list(p.cutoff + p.skin);
    const LennardJones lj(p.epsilon, p.sigma, p.cutoff);
    list.build(sys);
#ifdef BANC_AVANCE
    computeForcesAndSums(sys, list, lj);
#else
    computeForces(sys, list, lj);
#endif
    for (int step = 1; step <= warm; ++step) {
        for (int i = 0; i < sys.size(); ++i) {
            sys.v[i] += (0.5 * p.dt) * sys.f[i];
            sys.x[i] += p.dt * sys.v[i];
            sys.f[i] = Vec3{};
        }
        if (step % p.rebuildInterval == 0) list.build(sys);
#ifdef BANC_AVANCE
        computeForcesAndSums(sys, list, lj);
#else
        computeForces(sys, list, lj);
#endif
        for (int i = 0; i < sys.size(); ++i) sys.v[i] += (0.5 * p.dt) * sys.f[i];
    }
    list.build(sys);  // f nul au retour
    const double groups = list.first[sys.size()] / 4.0;
    std::fprintf(stderr, "# banc : %d atomes, %.0f groupes de 4, %zu paires de bord ; debut des evaluations\n",
                 sys.size(), groups, list.imagePairs.size());
    if (getenv("BANC_SIGNAL")) { std::fprintf(stderr, "BANC_DEBUT\n"); }
    double t = 0, e = 0;
    for (int k = 0; k < evals; ++k) {
        std::fill(sys.f.begin(), sys.f.end(), Vec3{});
        const double t0 = now();
        if (sums) e += computeForcesAndSums(sys, list, lj).energy;
#ifdef BANC_AVANCE
        else computeForcesAndAdvance(sys, list, lj, p.dt);  // versions du tour 4 : intégration comprise
#else
        else computeForces(sys, list, lj);
#endif
        t += now() - t0;
    }
    std::printf("%d atomes  %.0f groupes  %.4f s/eval  %.3f ns/groupe  (f0=%.6e e=%g)\n", sys.size(), groups,
                t / evals, 1e9 * t / evals / groups, sys.f[0].x, e);
    return 0;
}
