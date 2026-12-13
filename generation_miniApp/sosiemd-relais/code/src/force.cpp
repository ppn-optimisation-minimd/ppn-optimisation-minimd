#include "force.hpp"

#include <cstdint>
#include <cstring>

#if defined(__AVX2__) && defined(__FMA__)
#include <immintrin.h>
#endif

namespace {

// Renvoie x si keep est vrai, +0 sinon, sans branchement : les bits de x sont
// masqués par un entier, ce que le compilateur traduit par un déplacement
// conditionnel (cmov) et non par un saut.
inline double keepIf(bool keep, double x) {
    std::uint64_t bits;
    std::memcpy(&bits, &x, sizeof bits);
    bits &= -static_cast<std::uint64_t>(keep);
    std::memcpy(&x, &bits, sizeof bits);
    return x;
}

// Ajoute à fi et retranche de fj la force de la paire séparée de d = xi - xj.
//
// La force est calculée pour toutes les paires de la liste, puis annulée
// au-delà de la coupure : environ 29 % des paires de la liste sont au-delà, au
// hasard dans un liquide, et un test suivi d'un saut y serait mal prédit une
// fois sur trois. Une paire hors coupure ajoute exactement 0. (Écrit avec ?: ou
// en multipliant par (r2 < rc²), GCC remet un saut : il déplace le calcul de la
// force dans la branche où elle sert.) Une paire à distance nulle est une place
// de complément des listes (voir neighbor.hpp) : elle est ignorée de même.
template <bool withSums>
inline void addPair(const LennardJones& lj, const Vec3& d, Vec3& fi, Vec3& fj, PairSums& sums) {
    const double r2 = dot(d, d);
    const bool inside = r2 < lj.cutoffSquared && r2 > 0;
    const double inverseR2 = 1.0 / r2;
    const double q = lj.sigma6 * inverseR2 * inverseR2 * inverseR2;
    const double factor = keepIf(inside, 48.0 * lj.epsilon * q * (q - 0.5) * inverseR2);
    const Vec3 force = factor * d;
    fi += force;
    fj -= force;
    if constexpr (withSums) {
        sums.energy += keepIf(inside, 4.0 * lj.epsilon * q * (q - 1.0));
        sums.virial += factor * r2;
    }
}

#if defined(__AVX2__) && defined(__FMA__)

// Somme des quatre éléments d'un vecteur AVX.
inline double sum4(__m256d v) {
    const __m128d s = _mm_add_pd(_mm256_castpd256_pd128(v), _mm256_extractf128_pd(v, 1));
    return _mm_cvtsd_f64(_mm_add_sd(s, _mm_unpackhi_pd(s, s)));
}

// Constantes du calcul vectoriel de la force (voir pairFactors).
struct VectorConstants {
    __m256d cutoffSquared, sigma2, tiny, c1, c2, energyScale, one;

    explicit VectorConstants(const LennardJones& lj)
        : cutoffSquared(_mm256_set1_pd(lj.cutoffSquared)),
          sigma2(_mm256_set1_pd(lj.sigma2)),
          tiny(_mm256_set1_pd(lj.sigma2 * 0x1p-64)),
          c1(_mm256_set1_pd(48.0 * lj.epsilon / lj.sigma2)),
          c2(_mm256_set1_pd(24.0 * lj.epsilon / lj.sigma2)),
          energyScale(_mm256_set1_pd(4.0 * lj.epsilon)),
          one(_mm256_set1_pd(1.0)) {}
};

// Différences de quatre paires, en colonnes : x = (dx0 dx1 dx2 dx3), y, z.
struct Columns {
    __m256d x, y, z;
};

// Transpose quatre différences d0 … d3 (un Vec3 de 32 octets chacune, 4e
// élément nul) en colonnes.
inline Columns transpose(__m256d d0, __m256d d1, __m256d d2, __m256d d3) {
    const __m256d t0 = _mm256_unpacklo_pd(d0, d1);  // dx0 dx1 | dz0 dz1
    const __m256d t1 = _mm256_unpackhi_pd(d0, d1);  // dy0 dy1 | 0   0
    const __m256d t2 = _mm256_unpacklo_pd(d2, d3);  // dx2 dx3 | dz2 dz3
    const __m256d t3 = _mm256_unpackhi_pd(d2, d3);  // dy2 dy3 | 0   0
    return {_mm256_permute2f128_pd(t0, t2, 0x20), _mm256_permute2f128_pd(t1, t3, 0x20),
            _mm256_permute2f128_pd(t0, t2, 0x31)};
}

// Vec3 (sx, sy, sz, 0) des sommes des éléments de trois colonnes, sommés
// (s0 + s1) + (s2 + s3).
inline __m256d sumColumns(__m256d sx, __m256d sy, __m256d sz) {
    const __m256d a = _mm256_hadd_pd(sx, sy);                     // x0+x1 y0+y1 | x2+x3 y2+y3
    const __m256d b = _mm256_hadd_pd(sz, _mm256_setzero_pd());  // z0+z1 0     | z2+z3 0
    return _mm256_add_pd(_mm256_permute2f128_pd(a, b, 0x20), _mm256_permute2f128_pd(a, b, 0x31));
}

// Facteurs de force de quatre paires de différences d (en colonnes) : la force
// de la paire k est factor_k × d_k. Ajoute leurs énergies et viriels à energy et
// virial si withSums. Même calcul que addPair, à l'ordre des opérations près :
// - le facteur est écrit avec w = σ²/r² (même division que 1/r²) :
//   q = (σ/r)⁶ = w³ et 48ε q (q − ½) / r² = (c1 q − c2) w⁴, avec c1 = 48ε/σ² et
//   c2 = 24ε/σ² (deux multiplications et un fmsub de moins que la forme de
//   addPair, même valeur aux arrondis près) ; w⁴ = w² × w² est calculé en même
//   temps que q = w² × w, ce qui raccourcit la chaîne de dépendances après la
//   division (quatre opérations successives au lieu de cinq) ;
// - r² reçoit en plus tiny = σ²·2⁻⁶⁴ (dans la première fma, sans opération de
//   plus) : tiny est très inférieur à la précision de r² pour toute paire réelle
//   (r² ≥ 10⁻³ σ² s'en trouve changé au plus d'un arrondi), et pour une place de
//   complément (d = 0, r² = tiny) le facteur reste fini (≈ 48ε/σ² × 2⁴⁴⁸) : sa
//   force factor × 0 vaut exactement 0 sans masque. Seule la coupure est donc un
//   masque du facteur ; dans l'énergie et le viriel, les places r² ≤ tiny
//   (complément, ou paire à distance nulle) sont aussi masquées.
template <bool withSums>
inline __m256d pairFactors(const VectorConstants& c, const Columns& d, __m256d& energy, __m256d& virial) {
    const __m256d r2 = _mm256_fmadd_pd(d.z, d.z, _mm256_fmadd_pd(d.y, d.y, _mm256_fmadd_pd(d.x, d.x, c.tiny)));
    const __m256d inside = _mm256_cmp_pd(r2, c.cutoffSquared, _CMP_LT_OQ);
    const __m256d w = _mm256_div_pd(c.sigma2, r2);
    const __m256d w2 = _mm256_mul_pd(w, w);
    const __m256d q = _mm256_mul_pd(w2, w);
    const __m256d factor = _mm256_and_pd(inside, _mm256_mul_pd(_mm256_fmsub_pd(c.c1, q, c.c2), _mm256_mul_pd(w2, w2)));
    if constexpr (withSums) {
        const __m256d counted = _mm256_and_pd(inside, _mm256_cmp_pd(r2, c.tiny, _CMP_GT_OQ));
        energy = _mm256_add_pd(energy, _mm256_and_pd(counted, _mm256_mul_pd(_mm256_mul_pd(c.energyScale, q),
                                                                           _mm256_sub_pd(q, c.one))));
        virial = _mm256_add_pd(virial, _mm256_and_pd(counted, _mm256_mul_pd(factor, r2)));
    }
    return factor;
}

// Paires intérieures, version AVX2 : quatre voisins à la fois.
// - la liste de chaque atome est complétée à un multiple de 4 (au moins 4) par
//   des places qui désignent l'atome lui-même (voir neighbor.cpp) : la liste
//   d'un atome se parcourt donc par groupes de quatre, sans reste ;
// - le parcours est imbriqué (un atome, puis ses groupes) pour garder la force
//   sur i dans des registres pendant toute sa liste : f[i] n'est lu qu'une fois
//   et écrit qu'une fois par atome, au lieu d'un aller-retour mémoire à chaque
//   groupe.
//   L'ancien parcours en une seule boucle, qui repérait le changement d'atome
//   sans saut (`i += n == first[i + 1]`), avait un saut de boucle interne en
//   moins mais rechargeait et réécrivait f[i] à chaque groupe ; il était 1,6 %
//   plus lent sur le cas long et 3,9 % sur le cas du groupe (mesure du tour 2
//   du relais, itération 1) ;
// - les quatre différences d_k = xi - x[j_k] sont calculées chacune d'un bloc
//   (un Vec3 = 32 octets, 4e élément nul), puis transposées pour pairFactors ;
// - la force du voisin k est factor_k × d_k : factor_k est recopié dans les quatre
//   éléments d'un registre (une permutation par voisin, au lieu des deux d'une
//   transposition inverse de (fx, fy, fz)), puis f[j_k] -= factor_k × d_k en une
//   seule opération (fnmadd). Les voisins d'un groupe sont distincts ; une place
//   de complément retranche 0 de f[i]. (Recopier factor_k en écrivant factor en
//   mémoire puis en relisant chaque élément, sans permutation, a été essayé :
//   1,8 fois plus lent, les relectures attendent l'écriture ; mesure du tour 1
//   du relais, itération 10.)
// - la force sur i est accumulée en colonnes, avec les différences transposées
//   déjà calculées : fix += factor × dx, de même pour y et z (trois fma par
//   groupe, au lieu des deux mul, deux fma et deux add qui sommaient les quatre
//   forces en lignes) ; les trois colonnes sont sommées une fois par atome, en
//   fin de liste, et ajoutées à f[i] ;
// - si advance (computeForcesAndAdvance), l'atome i est intégré dès la fin de sa
//   liste : sa force est alors complète, puisque les paires de bord ont été
//   calculées avant et que les atomes suivants n'ont que des voisins j > i (voir
//   neighbor.hpp) ; pour la même raison, x[i] n'est plus lu par aucune paire et
//   peut être avancé. Mêmes opérations, dans le même ordre, que la passe
//   d'intégration de main.cpp (deux fma pour v, une pour x).
template <bool withSums, bool advance>
void interiorPairs(const LennardJones& lj, const NeighborList& list, System& system, double dt, PairSums& sums) {
    Vec3* const x = system.x.data();  // écrit seulement si advance, et seulement x[i] après sa liste
    Vec3* const v = system.v.data();
    Vec3* const f = system.f.data();
    const std::size_t* const first = list.first.data();
    const int* const neighbors = list.neighbors.data();
    const VectorConstants c(lj);
    const __m256d halfStep = _mm256_set1_pd(0.5 * dt), step = _mm256_set1_pd(dt);
    __m256d energy = _mm256_setzero_pd(), virial = _mm256_setzero_pd();

    // Un atome à la fois : la force sur i reste dans des registres pendant toute sa liste.
    const std::size_t atoms = system.x.size();
    for (std::size_t i = 0; i < atoms; ++i) {
        const __m256d xi = _mm256_load_pd(&x[i].x);
        __m256d fix = _mm256_setzero_pd(), fiy = fix, fiz = fix;
        for (std::size_t n = first[i]; n < first[i + 1]; n += 4) {
            const std::size_t j0 = neighbors[n], j1 = neighbors[n + 1], j2 = neighbors[n + 2], j3 = neighbors[n + 3];

            const __m256d d0 = _mm256_sub_pd(xi, _mm256_load_pd(&x[j0].x));
            const __m256d d1 = _mm256_sub_pd(xi, _mm256_load_pd(&x[j1].x));
            const __m256d d2 = _mm256_sub_pd(xi, _mm256_load_pd(&x[j2].x));
            const __m256d d3 = _mm256_sub_pd(xi, _mm256_load_pd(&x[j3].x));
            const Columns d = transpose(d0, d1, d2, d3);
            const __m256d factor = pairFactors<withSums>(c, d, energy, virial);
            fix = _mm256_fmadd_pd(factor, d.x, fix);
            fiy = _mm256_fmadd_pd(factor, d.y, fiy);
            fiz = _mm256_fmadd_pd(factor, d.z, fiz);

            const __m256d b0 = _mm256_permute4x64_pd(factor, 0x00), b1 = _mm256_permute4x64_pd(factor, 0x55);
            const __m256d b2 = _mm256_permute4x64_pd(factor, 0xAA), b3 = _mm256_permute4x64_pd(factor, 0xFF);
            double* const f0 = &f[j0].x;
            _mm256_store_pd(f0, _mm256_fnmadd_pd(b0, d0, _mm256_load_pd(f0)));
            double* const f1 = &f[j1].x;
            _mm256_store_pd(f1, _mm256_fnmadd_pd(b1, d1, _mm256_load_pd(f1)));
            double* const f2 = &f[j2].x;
            _mm256_store_pd(f2, _mm256_fnmadd_pd(b2, d2, _mm256_load_pd(f2)));
            double* const f3 = &f[j3].x;
            _mm256_store_pd(f3, _mm256_fnmadd_pd(b3, d3, _mm256_load_pd(f3)));
        }
        const __m256d fi = _mm256_add_pd(_mm256_load_pd(&f[i].x), sumColumns(fix, fiy, fiz));
        if constexpr (advance) {
            __m256d vi = _mm256_load_pd(&v[i].x);
            vi = _mm256_fmadd_pd(halfStep, fi, vi);  // fin du pas : v += dt/2 f
            vi = _mm256_fmadd_pd(halfStep, fi, vi);  // début du suivant : v += dt/2 f
            _mm256_store_pd(&v[i].x, vi);
            _mm256_store_pd(&x[i].x, _mm256_fmadd_pd(step, vi, xi));  // x += dt v
            _mm256_store_pd(&f[i].x, _mm256_setzero_pd());            // f nul pour le pas suivant
        } else {
            _mm256_store_pd(&f[i].x, fi);
        }
    }
    if constexpr (withSums) {
        sums.energy += sum4(energy);
        sums.virial += sum4(virial);
    }
}

// Ajoute à fi et retranche de fj la force b × d (b : facteur recopié dans les
// quatre éléments), dans cet ordre : fi et fj peuvent être le même atome.
inline void applyPair(double* fi, double* fj, __m256d b, __m256d d) {
    _mm256_store_pd(fi, _mm256_fmadd_pd(b, d, _mm256_load_pd(fi)));
    _mm256_store_pd(fj, _mm256_fnmadd_pd(b, d, _mm256_load_pd(fj)));
}

// Paires à travers les bords, version AVX2 : quatre paires à la fois, avec
// pairFactors. La liste est complétée à un multiple de 4 par des paires de
// distance nulle (voir neighbor.hpp), sans effet. Les paires d'un même atome se
// suivent : un atome peut donc figurer plusieurs fois dans un groupe, et les
// forces sont ajoutées paire par paire, chaque lecture de f suivant l'écriture
// précédente.
template <bool withSums>
void boundaryPairs(const LennardJones& lj, const NeighborList& list, const std::vector<Vec3>& positions,
                   std::vector<Vec3>& forces, PairSums& sums) {
    const Vec3* const x = positions.data();
    Vec3* const f = forces.data();
    const Vec3* const shifts = list.imageShifts.data();
    const ImagePair* const pairs = list.imagePairs.data();
    const std::size_t total = list.imagePairs.size();
    const VectorConstants c(lj);
    __m256d energy = _mm256_setzero_pd(), virial = _mm256_setzero_pd();

    // d = (x[i] - x[j]) - décalage, dans le même ordre que la version portable
    auto difference = [&](const ImagePair& p) {
        return _mm256_sub_pd(_mm256_sub_pd(_mm256_load_pd(&x[p.i].x), _mm256_load_pd(&x[p.j].x)),
                             _mm256_load_pd(&shifts[p.image].x));
    };
    for (std::size_t n = 0; n < total; n += 4) {
        const ImagePair* const p = pairs + n;
        const __m256d d0 = difference(p[0]), d1 = difference(p[1]), d2 = difference(p[2]), d3 = difference(p[3]);
        const __m256d factor = pairFactors<withSums>(c, transpose(d0, d1, d2, d3), energy, virial);
        applyPair(&f[p[0].i].x, &f[p[0].j].x, _mm256_permute4x64_pd(factor, 0x00), d0);
        applyPair(&f[p[1].i].x, &f[p[1].j].x, _mm256_permute4x64_pd(factor, 0x55), d1);
        applyPair(&f[p[2].i].x, &f[p[2].j].x, _mm256_permute4x64_pd(factor, 0xAA), d2);
        applyPair(&f[p[3].i].x, &f[p[3].j].x, _mm256_permute4x64_pd(factor, 0xFF), d3);
    }
    if constexpr (withSums) {
        sums.energy += sum4(energy);
        sums.virial += sum4(virial);
    }
}

#else

// Paires intérieures, version portable. Si advance, l'atome i est intégré dès la
// fin de sa liste (voir la version AVX2).
template <bool withSums, bool advance>
void interiorPairs(const LennardJones& lj, const NeighborList& list, System& system, double dt, PairSums& sums) {
    std::vector<Vec3>& x = system.x;
    std::vector<Vec3>& v = system.v;
    std::vector<Vec3>& f = system.f;
    for (int i = 0; i < system.size(); ++i) {
        const Vec3 xi = x[i];
        Vec3 fi;
        for (std::size_t n = list.first[i]; n < list.first[i + 1]; ++n) {
            const int j = list.neighbors[n];
            addPair<withSums>(lj, xi - x[j], fi, f[j], sums);
        }
        f[i] += fi;
        if constexpr (advance) {
            v[i] += (0.5 * dt) * f[i];
            v[i] += (0.5 * dt) * f[i];
            x[i] += dt * v[i];
            f[i] = Vec3{};
        }
    }
}

// Paires à travers les bords, version portable.
template <bool withSums>
void boundaryPairs(const LennardJones& lj, const NeighborList& list, const std::vector<Vec3>& x,
                   std::vector<Vec3>& f, PairSums& sums) {
    for (const ImagePair& pair : list.imagePairs) {
        const Vec3 d = x[pair.i] - x[pair.j] - list.imageShifts[pair.image];
        addPair<withSums>(lj, d, f[pair.i], f[pair.j], sums);
    }
}

#endif

template <bool withSums, bool advance>
PairSums compute(System& system, const NeighborList& list, const LennardJones& potential, double dt) {
    const LennardJones lj = potential;
    PairSums sums;

    // f est nul à l'entrée (voir force.hpp). Les paires à travers les bords sont
    // calculées d'abord : la force d'un atome est ainsi complète dès que la boucle
    // intérieure a parcouru sa liste, ce que demande advance.
    boundaryPairs<withSums>(lj, list, system.x, system.f, sums);  // paires à travers les bords périodiques
    interiorPairs<withSums, advance>(lj, list, system, dt, sums);  // liste CSR
    return sums;
}

}  // namespace

PairSums computeForcesAndSums(System& system, const NeighborList& list, const LennardJones& potential) {
    return compute<true, false>(system, list, potential, 0.0);
}

void computeForcesAndAdvance(System& system, const NeighborList& list, const LennardJones& potential, double dt) {
    compute<false, true>(system, list, potential, dt);
}
