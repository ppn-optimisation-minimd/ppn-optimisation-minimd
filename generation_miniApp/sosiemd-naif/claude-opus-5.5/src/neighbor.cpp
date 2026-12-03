#include "neighbor.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <numeric>
#include <stdexcept>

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

// Place réservée une fois pour toutes d'après la densité moyenne, pour éviter les
// copies de vector quand il grandit ; la part inutilisée n'occupe pas de mémoire.
void reservePairs(NeighborList& list, const System& system) {
    const double pi = 3.14159265358979323846;
    const double density = system.size() / system.volume();
    const double neighborsPerAtom = 0.5 * density * 4.0 / 3.0 * pi * std::pow(list.cutoff, 3);
    list.neighbors.reserve(static_cast<std::size_t>(1.1 * neighborsPerAtom * system.size()));
}

// Ajoute à la liste les paires de l'atome i. Le premier intervalle de ranges est
// celui qui contient i. found est un espace de travail.
void addPairsOfAtom(NeighborList& list, const System& system, int i, int noImage,
                    const std::vector<AtomRange>& ranges, std::vector<int>& found) {
    const double cutoffSquared = list.cutoff * list.cutoff;
    list.first[i] = list.neighbors.size();

    int count = findWithin(system.x, system.x[i], i + 1, ranges[0].end, cutoffSquared, found.data());
    for (std::size_t n = 1; n < ranges.size(); ++n) {
        const AtomRange& range = ranges[n];
        const Vec3 position = system.x[i] - list.imageShifts[range.image];
        int* const end = found.data() + count;
        const int added = findWithin(system.x, position, range.begin, range.end, cutoffSquared, end);
        if (range.image == noImage)
            count += added;
        else
            for (int k = 0; k < added; ++k) list.imagePairs.push_back({i, end[k], range.image});
    }
    list.neighbors.insert(list.neighbors.end(), found.begin(), found.begin() + count);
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

    std::vector<AtomRange> ranges;
    std::vector<int> found;
    for (int cz = 0; cz < grid.az.cells; ++cz)
        for (int cy = 0; cy < grid.ay.cells; ++cy)
            for (int cx = 0; cx < grid.ax.cells; ++cx) {
                grid.halfStencil(cx, cy, cz, ranges);
                std::size_t candidates = 0;
                for (const AtomRange& range : ranges) candidates += range.end - range.begin;
                found.resize(std::max(found.size(), candidates));

                const int cell = grid.cellIndex(cx, cy, cz);
                for (int i = grid.cellStart[cell]; i < grid.cellStart[cell + 1]; ++i)
                    addPairsOfAtom(*this, system, i, grid.noImage(), ranges, found);
            }
    first[system.size()] = neighbors.size();
}
