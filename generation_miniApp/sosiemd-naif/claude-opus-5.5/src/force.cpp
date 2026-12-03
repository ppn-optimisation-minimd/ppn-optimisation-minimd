#include "force.hpp"

#include <algorithm>

namespace {

// Ajoute à fi et retranche de fj la force de la paire séparée de d = xi - xj.
template <bool withSums>
inline void addPair(const LennardJones& lj, const Vec3& d, Vec3& fi, Vec3& fj, PairSums& sums) {
    const double r2 = dot(d, d);
    if (r2 >= lj.cutoffSquared) return;
    const double inverseR2 = 1.0 / r2;
    const double q = lj.sigma6 * inverseR2 * inverseR2 * inverseR2;
    const double factor = 48.0 * lj.epsilon * q * (q - 0.5) * inverseR2;
    const Vec3 force = factor * d;
    fi += force;
    fj -= force;
    if constexpr (withSums) {
        sums.energy += 4.0 * lj.epsilon * q * (q - 1.0);
        sums.virial += factor * r2;
    }
}

template <bool withSums>
PairSums compute(System& system, const NeighborList& list, const LennardJones& potential) {
    const LennardJones lj = potential;
    const std::vector<Vec3>& x = system.x;
    std::vector<Vec3>& f = system.f;
    PairSums sums;

    std::fill(f.begin(), f.end(), Vec3{});

    // Paires intérieures
    for (int i = 0; i < system.size(); ++i) {
        const Vec3 xi = x[i];
        Vec3 fi;
        for (std::size_t n = list.first[i]; n < list.first[i + 1]; ++n) {
            const int j = list.neighbors[n];
            addPair<withSums>(lj, xi - x[j], fi, f[j], sums);
        }
        f[i] += fi;
    }

    // Paires à travers les bords périodiques
    for (const ImagePair& pair : list.imagePairs) {
        const Vec3 d = x[pair.i] - x[pair.j] - list.imageShifts[pair.image];
        addPair<withSums>(lj, d, f[pair.i], f[pair.j], sums);
    }
    return sums;
}

}  // namespace

void computeForces(System& system, const NeighborList& list, const LennardJones& potential) {
    compute<false>(system, list, potential);
}

PairSums computeForcesAndSums(System& system, const NeighborList& list, const LennardJones& potential) {
    return compute<true>(system, list, potential);
}
