#include "neighbor.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <numeric>
#include <stdexcept>

#if defined(__AVX2__) && defined(__FMA__)
#include <immintrin.h>
#endif

namespace {

// std::isfinite n'est pas fiable avec -ffast-math : on regarde l'exposant.
bool isFinite(double x) {
    std::uint64_t bits;
    std::memcpy(&bits, &x, sizeof bits);
    return ((bits >> 52) & 0x7ff) != 0x7ff;
}

double wrapCoordinate(double x, double length) {
    const double boxes = std::floor(x / length);
    if (!isFinite(x) || std::abs(boxes) > 1e9)
        throw std::runtime_error("la simulation a divergé : position infinie ou très loin de la boîte");
    x -= length * boxes;
    return x >= 0 && x < length ? x : 0.0;  // l'arrondi peut sortir de [0, length)
}

void wrapPositions(System& system) {
    for (Vec3& x : system.x)
        x = {wrapCoordinate(x.x, system.box.x),
             wrapCoordinate(x.y, system.box.y),
             wrapCoordinate(x.z, system.box.z)};
}

// Découpage en cellules de la boîte dans une direction. Les cellules sont
// numérotées sans limite : celles hors de [0, cells) sont des images périodiques.
struct GridAxis {
    double length;
    int cells;
    int reach;     // nombre de cellules à explorer de part et d'autre
    int maxImage;  // plus grand décalage périodique rencontré, en longueurs de boîte

    GridAxis(double boxLength, double minCellSize, double cutoff) : length(boxLength) {
        cells = std::max(1, static_cast<int>(length / minCellSize));
        reach = static_cast<int>(std::ceil(cutoff * cells / length));
        maxImage = (cells - 1 + reach) / cells;
    }

    int cellOf(double x) const { return std::min(cells - 1, static_cast<int>(x * (cells / length))); }
    int imageOf(int cell) const { return (cell + maxImage * cells) / cells - maxImage; }
    int imageCount() const { return 2 * maxImage + 1; }
};

// Intervalle d'atomes [begin, end) d'une suite de cellules contiguës.
struct AtomRange {
    int begin, end;
    int image;
};

// Cellules cell + begin à cell + end - 1, relativement à une cellule cell.
struct CellSpan {
    int begin, end;
};

struct Grid {
    GridAxis ax, ay, az;
    std::vector<int> cellStart;  // atomes de la cellule c : cellStart[c] à cellStart[c + 1] - 1

    // Cellules d'environ une demi-portée, mais jamais plus nombreuses que les
    // atomes. La petite marge couvre les arrondis quand une paire est exactement
    // à la distance cutoff.
    static Grid create(const System& system, double cutoff) {
        const double margin = cutoff * (1 + 1e-10);
        const double size = std::max(0.5 * margin, std::cbrt(system.volume() / system.size()));
        return {{system.box.x, size, margin}, {system.box.y, size, margin}, {system.box.z, size, margin}, {}};
    }

    int cellCount() const { return ax.cells * ay.cells * az.cells; }
    int cellIndex(int cx, int cy, int cz) const { return (cz * ay.cells + cy) * ax.cells + cx; }
    int cellOf(const Vec3& x) const { return cellIndex(ax.cellOf(x.x), ay.cellOf(x.y), az.cellOf(x.z)); }

    int imageIndex(int ix, int iy, int iz) const {
        return ((iz + az.maxImage) * ay.imageCount() + iy + ay.maxImage) * ax.imageCount() + ix + ax.maxImage;
    }
    int noImage() const { return imageIndex(0, 0, 0); }

    std::vector<Vec3> imageShifts() const {
        std::vector<Vec3> shifts;
        for (int iz = -az.maxImage; iz <= az.maxImage; ++iz)
            for (int iy = -ay.maxImage; iy <= ay.maxImage; ++iy)
                for (int ix = -ax.maxImage; ix <= ax.maxImage; ++ix)
                    shifts.push_back({ix * ax.length, iy * ay.length, iz * az.length});
        return shifts;
    }

    // Vrai si le demi-voisinage de la cellule (cx, cy, cz) est entièrement dans la
    // boîte : chacune de ses rangées est alors un seul intervalle sans décalage
    // périodique, à une distance fixe de la cellule dans la numérotation (innerRows).
    bool isInner(int cx, int cy, int cz) const {
        return cx >= ax.reach && cx + ax.reach < ax.cells && cy >= ay.reach && cy + ay.reach < ay.cells &&
               cz + az.reach < az.cells;
    }

    // Rangées du demi-voisinage d'une cellule intérieure, dans l'ordre de
    // halfStencil : cellules d'indice cell + begin à cell + end - 1.
    std::vector<CellSpan> innerRows() const {
        std::vector<CellSpan> rows;
        for (int dz = 0; dz <= az.reach; ++dz)
            for (int dy = (dz == 0 ? 0 : -ay.reach); dy <= ay.reach; ++dy) {
                const int row = (dz * ay.cells + dy) * ax.cells;
                rows.push_back({row + ((dz == 0 && dy == 0) ? 0 : -ax.reach), row + ax.reach + 1});
            }
        return rows;
    }

    // Demi-voisinage de la cellule (cx, cy, cz) : elle-même, puis les cellules
    // dont le décalage (dz, dy, dx) est positif dans l'ordre lexicographique.
    // Des deux cellules d'une paire, une seule voit l'autre dans ce demi-voisinage.
    void halfStencil(int cx, int cy, int cz, std::vector<AtomRange>& ranges) const {
        ranges.clear();
        for (int dz = 0; dz <= az.reach; ++dz)
            for (int dy = (dz == 0 ? 0 : -ay.reach); dy <= ay.reach; ++dy) {
                const int iz = az.imageOf(cz + dz);
                const int iy = ay.imageOf(cy + dy);
                const int row = cellIndex(0, cy + dy - iy * ay.cells, cz + dz - iz * az.cells);
                // La rangée de cellules est coupée aux frontières périodiques en x.
                const int begin = (dz == 0 && dy == 0) ? cx : cx - ax.reach;
                const int end = cx + ax.reach + 1;
                for (int ix = ax.imageOf(begin); ix * ax.cells < end; ++ix) {
                    const int from = std::max(begin - ix * ax.cells, 0);
                    const int to = std::min(end - ix * ax.cells, ax.cells);
                    ranges.push_back({cellStart[row + from], cellStart[row + to], imageIndex(ix, iy, iz)});
                }
            }
    }
};

// Renumérote les atomes par cellule (tri par dénombrement) et remplit cellStart.
void sortAtoms(System& system, Grid& grid) {
    const int count = system.size();
    std::vector<int>& start = grid.cellStart;
    start.assign(grid.cellCount() + 1, 0);
    for (const Vec3& x : system.x) ++start[grid.cellOf(x)];
    std::partial_sum(start.begin(), start.end(), start.begin());

    // start[c] est la fin de la cellule c ; le remplissage à rebours en fait le début.
    std::vector<int> order(count);
    for (int i = count - 1; i >= 0; --i) order[--start[grid.cellOf(system.x[i])]] = i;

    // Les forces vont être recalculées : leur tableau sert d'espace de travail.
    std::vector<Vec3>& scratch = system.f;
    for (int i = 0; i < count; ++i) scratch[i] = system.x[order[i]];
    system.x.swap(scratch);
    for (int i = 0; i < count; ++i) scratch[i] = system.v[order[i]];
    system.v.swap(scratch);
}

// Écrit dans found les atomes de [begin, end) situés à une distance de position
// inférieure ou égale à la coupure ; renvoie leur nombre.
int findWithin(const std::vector<Vec3>& x, const Vec3& position, int begin, int end, double cutoffSquared, int* found) {
    int count = 0;
    for (int j = begin; j < end; ++j) {
        const Vec3 d = position - x[j];
        found[count] = j;
        count += dot(d, d) <= cutoffSquared;
    }
    return count;
}

#if defined(__AVX2__) && defined(__FMA__)

// Table de compaction pour _mm_shuffle_epi8 : pour chaque masque de 4 bits, les
// octets à prendre pour ranger en tête, dans l'ordre, les entiers de 32 bits
// dont le bit est à 1 (0x80 : octet mis à zéro), et le nombre de ces bits.
struct CompressTable {
    alignas(16) std::uint8_t bytes[16][16];
    int ones[16];

    CompressTable() {
        for (int mask = 0; mask < 16; ++mask) {
            int out = 0;
            for (int lane = 0; lane < 4; ++lane)
                if (mask & (1 << lane)) {
                    for (int b = 0; b < 4; ++b) bytes[mask][4 * out + b] = static_cast<std::uint8_t>(4 * lane + b);
                    ++out;
                }
            ones[mask] = out;
            for (; out < 4; ++out)
                for (int b = 0; b < 4; ++b) bytes[mask][4 * out + b] = 0x80;
        }
    }
};
const CompressTable compressTable;

// Idem pour les atomes candidates[0, size), version AVX2 : quatre candidats à la
// fois. Les positions sont lues d'un bloc et transposées (comme dans force.cpp),
// le test donne un masque de 4 bits, et les indices retenus sont rangés en tête
// d'un vecteur (pshufb, table ci-dessus) écrit en entier à found + count.
// candidates doit être lisible jusqu'à candidates[size + 2] (valeurs quelconques
// mais valides) et found doit avoir 3 places de plus que le résultat.
int findAmong(const std::vector<Vec3>& positions, const Vec3& position, const int* candidates, int size,
              double cutoffSquared, int* found) {
    const Vec3* const x = positions.data();
    const __m256d xi = _mm256_set1_pd(position.x), yi = _mm256_set1_pd(position.y), zi = _mm256_set1_pd(position.z);
    const __m256d limit = _mm256_set1_pd(cutoffSquared);
    int count = 0;
    for (int k = 0; k < size; k += 4) {
        const int* const j = candidates + k;
        const __m256d a0 = _mm256_load_pd(&x[j[0]].x), a1 = _mm256_load_pd(&x[j[1]].x);
        const __m256d a2 = _mm256_load_pd(&x[j[2]].x), a3 = _mm256_load_pd(&x[j[3]].x);
        const __m256d t0 = _mm256_unpacklo_pd(a0, a1);  // x0 x1 | z0 z1
        const __m256d t1 = _mm256_unpackhi_pd(a0, a1);  // y0 y1 | 0  0
        const __m256d t2 = _mm256_unpacklo_pd(a2, a3);  // x2 x3 | z2 z3
        const __m256d t3 = _mm256_unpackhi_pd(a2, a3);  // y2 y3 | 0  0
        const __m256d dx = _mm256_sub_pd(xi, _mm256_permute2f128_pd(t0, t2, 0x20));
        const __m256d dy = _mm256_sub_pd(yi, _mm256_permute2f128_pd(t1, t3, 0x20));
        const __m256d dz = _mm256_sub_pd(zi, _mm256_permute2f128_pd(t0, t2, 0x31));
        const __m256d r2 = _mm256_fmadd_pd(dz, dz, _mm256_fmadd_pd(dy, dy, _mm256_mul_pd(dx, dx)));

        // bits des candidats retenus, limités aux places k .. size - 1
        const int mask = _mm256_movemask_pd(_mm256_cmp_pd(r2, limit, _CMP_LE_OQ)) & (15 >> std::max(0, 4 - (size - k)));
        const __m128i indices = _mm_loadu_si128(reinterpret_cast<const __m128i*>(j));
        const __m128i order = _mm_load_si128(reinterpret_cast<const __m128i*>(compressTable.bytes[mask]));
        _mm_storeu_si128(reinterpret_cast<__m128i*>(found + count), _mm_shuffle_epi8(indices, order));
        count += compressTable.ones[mask];
    }
    return count;
}

#else

// Idem pour les atomes candidates[0, size).
int findAmong(const std::vector<Vec3>& x, const Vec3& position, const int* candidates, int size,
              double cutoffSquared, int* found) {
    int count = 0;
    for (int k = 0; k < size; ++k) {
        const int j = candidates[k];
        const Vec3 d = position - x[j];
        found[count] = j;
        count += dot(d, d) <= cutoffSquared;
    }
    return count;
}

#endif

// Place réservée une fois pour toutes d'après la densité moyenne, pour éviter les
// copies de vector quand il grandit ; la part inutilisée n'occupe pas de mémoire.
// Le complément de chaque liste à un multiple de 4 ajoute au plus 4 places par atome.
void reservePairs(NeighborList& list, const System& system) {
    const double pi = 3.14159265358979323846;
    const double density = system.size() / system.volume();
    const double neighborsPerAtom = 0.5 * density * 4.0 / 3.0 * pi * std::pow(list.cutoff, 3);
    list.neighbors.reserve(static_cast<std::size_t>((1.1 * neighborsPerAtom + 4) * system.size()));
}

// Demi-voisinage d'une cellule, préparé une fois pour tous ses atomes :
// - interior : les atomes des intervalles sans décalage périodique, bout à bout et
//   dans l'ordre de halfStencil (size premiers éléments). Le premier intervalle
//   commence au premier atome de la cellule elle-même. Les trois places suivantes
//   valent 0 : elles permettent de lire les candidats par groupes de quatre ;
// - images : les intervalles avec décalage périodique (cellules du bord) ;
// - candidates : le nombre total d'atomes des intervalles (avec ou sans décalage).
struct CellNeighborhood {
    int cellBegin = 0;
    int size = 0;
    std::size_t candidates = 0;
    std::vector<int> interior;
    std::vector<AtomRange> images;

    void prepare(const std::vector<AtomRange>& ranges, int noImage) {
        cellBegin = ranges[0].begin;
        candidates = 0;
        for (const AtomRange& range : ranges) candidates += range.end - range.begin;
        // Les indices sont écrits par blocs de 8 (boucle de longueur fixe), ce qui
        // déborde d'au plus 7 places après le dernier intervalle.
        if (interior.size() < candidates + 8) interior.resize(candidates + 8);

        images.clear();
        int* out = interior.data();
        for (const AtomRange& range : ranges) {
            if (range.image != noImage) {
                images.push_back(range);
                continue;
            }
            out = writeRange(out, range.begin, range.end);
        }
        size = static_cast<int>(out - interior.data());
        out[0] = out[1] = out[2] = 0;  // remplace le débordement : indices lus, valides
    }

    // Idem pour une cellule intérieure (Grid::isInner), sans passer par
    // halfStencil : mêmes intervalles, dans le même ordre, aucun décalage.
    void prepareInner(const Grid& grid, int cell, const std::vector<CellSpan>& rows) {
        const int* const start = grid.cellStart.data() + cell;
        cellBegin = start[0];
        candidates = 0;
        for (const CellSpan& row : rows) candidates += start[row.end] - start[row.begin];
        if (interior.size() < candidates + 8) interior.resize(candidates + 8);

        images.clear();
        int* out = interior.data();
        for (const CellSpan& row : rows) out = writeRange(out, start[row.begin], start[row.end]);
        size = static_cast<int>(out - interior.data());
        out[0] = out[1] = out[2] = 0;  // remplace le débordement : indices lus, valides
    }

private:
    // Écrit begin … end - 1 à partir de out, par blocs de 8 (boucle de longueur
    // fixe, qui déborde d'au plus 7 places) ; renvoie out + end - begin.
    static int* writeRange(int* out, int begin, int end) {
#if defined(__AVX2__) && defined(__FMA__)
        __m256i indices = _mm256_add_epi32(_mm256_set1_epi32(begin), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
        for (int k = 0; k < end - begin; k += 8) {
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(out + k), indices);
            indices = _mm256_add_epi32(indices, _mm256_set1_epi32(8));
        }
#else
        for (int k = 0; k < end - begin; k += 8)
            for (int l = 0; l < 8; ++l) out[k + l] = begin + k + l;
#endif
        return out + (end - begin);
    }
};

// Ajoute à la liste les paires de l'atome i, qui appartient à la cellule dont le
// demi-voisinage est hood. found est un espace de travail. Les candidats de la
// cellule elle-même qui précèdent i ou sont i ne sont pas parcourus : l'atome i
// commence à la place i + 1 - cellBegin de hood.interior.
//
// La liste de i est complétée à un multiple de 4, et à au moins 4, par des places
// qui désignent i lui-même : la boucle de forces la parcourt par groupes de
// quatre (force.cpp). Une telle place est à distance nulle et sa force est ignorée.
void addPairsOfAtom(NeighborList& list, const System& system, int i, const CellNeighborhood& hood,
                    std::vector<int>& found) {
    const double cutoffSquared = list.cutoff * list.cutoff;
    list.first[i] = list.neighbors.size();

    const int skip = i + 1 - hood.cellBegin;
    const int count = findAmong(system.x, system.x[i], hood.interior.data() + skip, hood.size - skip, cutoffSquared,
                                found.data());
    for (const AtomRange& range : hood.images) {
        const Vec3 position = system.x[i] - list.imageShifts[range.image];
        int* const end = found.data() + count;
        const int added = findWithin(system.x, position, range.begin, range.end, cutoffSquared, end);
        for (int k = 0; k < added; ++k) list.imagePairs.push_back({i, end[k], range.image});
    }
    list.neighbors.insert(list.neighbors.end(), found.begin(), found.begin() + count);
    list.neighbors.resize(list.first[i] + std::max(4, (count + 3) / 4 * 4), i);
}

}  // namespace

void NeighborList::build(System& system) {
    wrapPositions(system);
    Grid grid = Grid::create(system, cutoff);
    sortAtoms(system, grid);

    imageShifts = grid.imageShifts();
    imagePairs.clear();
    neighbors.clear();
    reservePairs(*this, system);
    first.resize(system.size() + 1);

    const std::vector<CellSpan> innerRows = grid.innerRows();
    std::vector<AtomRange> ranges;
    CellNeighborhood hood;
    std::vector<int> found;
    for (int cz = 0; cz < grid.az.cells; ++cz)
        for (int cy = 0; cy < grid.ay.cells; ++cy)
            for (int cx = 0; cx < grid.ax.cells; ++cx) {
                const int cell = grid.cellIndex(cx, cy, cz);
                if (grid.isInner(cx, cy, cz)) {
                    hood.prepareInner(grid, cell, innerRows);
                } else {
                    grid.halfStencil(cx, cy, cz, ranges);
                    hood.prepare(ranges, grid.noImage());
                }
                found.resize(std::max(found.size(), hood.candidates + 3));

                for (int i = grid.cellStart[cell]; i < grid.cellStart[cell + 1]; ++i)
                    addPairsOfAtom(*this, system, i, hood, found);
            }
    first[system.size()] = neighbors.size();
    while (imagePairs.size() % 4 != 0) imagePairs.push_back({0, 0, grid.noImage()});  // voir neighbor.hpp
    std::fill(system.f.begin(), system.f.end(), Vec3{});                              // voir neighbor.hpp
}
