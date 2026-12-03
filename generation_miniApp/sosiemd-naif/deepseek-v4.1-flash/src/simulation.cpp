#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {

constexpr double PI = 3.141592653589793238462643383279502884;
constexpr double RNG_MODULUS = 2147483647.0;

double wrapCoordinate(double value, double length) {
    double result = std::fmod(value, length);
    if (result < 0.0) {
        result += length;
    }
    if (result >= length) {
        result = 0.0;
    }
    return result;
}

long long nextRandom(long long& state) {
    state = (16807LL * state) % 2147483647LL;
    return state;
}

int cellRangeLow(int cell_count) {
    return cell_count >= 3 ? -1 : 0;
}

int cellRangeHigh(int cell_count) {
    return cell_count >= 3 ? 1 : cell_count - 1;
}

} // namespace

Simulation::Simulation(const Config& config) : config_(config) {
    setupGeometry();
    buildCellNeighborTable();
}

void Simulation::setupGeometry() {
    const long long atoms = 4LL * config_.nx * config_.ny * config_.nz;
    atom_count_ = static_cast<std::size_t>(atoms);

    const double lattice = std::cbrt(4.0 / config_.density);
    box_x_ = config_.nx * lattice;
    box_y_ = config_.ny * lattice;
    box_z_ = config_.nz * lattice;
    volume_ = box_x_ * box_y_ * box_z_;

    sigma6_ = std::pow(config_.sigma, 6.0);
    cutoff2_ = config_.cutoff * config_.cutoff;
    const double list_cutoff = config_.cutoff + config_.skin;
    list_cutoff2_ = list_cutoff * list_cutoff;

    const auto countCells = [&](double length) -> int {
        const double value = std::floor(length / list_cutoff);
        if (value > static_cast<double>(std::numeric_limits<int>::max())) {
            throw std::runtime_error("neighbor cell count is too large");
        }
        return value < 1.0 ? 1 : static_cast<int>(value);
    };

    cells_x_ = countCells(box_x_);
    cells_y_ = countCells(box_y_);
    cells_z_ = countCells(box_z_);

    const long long cells = static_cast<long long>(cells_x_) * cells_y_ * cells_z_;
    if (cells > std::numeric_limits<int>::max()) {
        throw std::runtime_error("neighbor cell count is too large");
    }
    cell_count_ = static_cast<int>(cells);

    inverse_cell_x_ = static_cast<double>(cells_x_) / box_x_;
    inverse_cell_y_ = static_cast<double>(cells_y_) / box_y_;
    inverse_cell_z_ = static_cast<double>(cells_z_) / box_z_;
}

void Simulation::buildCellNeighborTable() {
    cell_neighbor_offset_.resize(static_cast<std::size_t>(cell_count_) + 1);
    cell_neighbors_.clear();
    cell_neighbors_.reserve(static_cast<std::size_t>(cell_count_) * 27);

    const int x_low = cellRangeLow(cells_x_);
    const int x_high = cellRangeHigh(cells_x_);
    const int y_low = cellRangeLow(cells_y_);
    const int y_high = cellRangeHigh(cells_y_);
    const int z_low = cellRangeLow(cells_z_);
    const int z_high = cellRangeHigh(cells_z_);

    for (int cell = 0; cell < cell_count_; ++cell) {
        cell_neighbor_offset_[cell] = static_cast<int>(cell_neighbors_.size());
        const int cx = cell % cells_x_;
        const int rest = cell / cells_x_;
        const int cy = rest % cells_y_;
        const int cz = rest / cells_y_;

        for (int dz = z_low; dz <= z_high; ++dz) {
            const int iz = (cz + dz + cells_z_) % cells_z_;
            for (int dy = y_low; dy <= y_high; ++dy) {
                const int iy = (cy + dy + cells_y_) % cells_y_;
                for (int dx = x_low; dx <= x_high; ++dx) {
                    const int ix = (cx + dx + cells_x_) % cells_x_;
                    cell_neighbors_.push_back((iz * cells_y_ + iy) * cells_x_ + ix);
                }
            }
        }
    }
    cell_neighbor_offset_[cell_count_] = static_cast<int>(cell_neighbors_.size());
}

void Simulation::initialize() {
    x_.resize(atom_count_);
    y_.resize(atom_count_);
    z_.resize(atom_count_);
    vx_.resize(atom_count_);
    vy_.resize(atom_count_);
    vz_.resize(atom_count_);
    fx_.assign(atom_count_, 0.0);
    fy_.assign(atom_count_, 0.0);
    fz_.assign(atom_count_, 0.0);
    neighbor_offset_.resize(atom_count_ + 1);

    const double lattice = std::cbrt(4.0 / config_.density);
    const int twice_nx = 2 * config_.nx;
    const int twice_ny = 2 * config_.ny;
    const int twice_nz = 2 * config_.nz;
    std::size_t index = 0;

    for (int k = 0; k < twice_nz; ++k) {
        for (int j = 0; j < twice_ny; ++j) {
            for (int i = 0; i < twice_nx; ++i) {
                if (((i + j + k) & 1) != 0) {
                    continue;
                }
                x_[index] = 0.5 * i * lattice;
                y_[index] = 0.5 * j * lattice;
                z_[index] = 0.5 * k * lattice;

                long long state = static_cast<long long>(k) * twice_ny * twice_nx +
                                  static_cast<long long>(j) * twice_nx + i + 1;
                for (int ignored = 0; ignored < 5; ++ignored) {
                    nextRandom(state);
                }
                vx_[index] = static_cast<double>(nextRandom(state)) / RNG_MODULUS;
                for (int ignored = 0; ignored < 5; ++ignored) {
                    nextRandom(state);
                }
                vy_[index] = static_cast<double>(nextRandom(state)) / RNG_MODULUS;
                for (int ignored = 0; ignored < 5; ++ignored) {
                    nextRandom(state);
                }
                vz_[index] = static_cast<double>(nextRandom(state)) / RNG_MODULUS;
                ++index;
            }
        }
    }

    double mean_x = 0.0;
    double mean_y = 0.0;
    double mean_z = 0.0;
    for (std::size_t i = 0; i < atom_count_; ++i) {
        mean_x += vx_[i];
        mean_y += vy_[i];
        mean_z += vz_[i];
    }
    mean_x /= static_cast<double>(atom_count_);
    mean_y /= static_cast<double>(atom_count_);
    mean_z /= static_cast<double>(atom_count_);

    double sum_v2 = 0.0;
    for (std::size_t i = 0; i < atom_count_; ++i) {
        vx_[i] -= mean_x;
        vy_[i] -= mean_y;
        vz_[i] -= mean_z;
        sum_v2 += vx_[i] * vx_[i] + vy_[i] * vy_[i] + vz_[i] * vz_[i];
    }

    const double temperature = sum_v2 / static_cast<double>(3 * atom_count_ - 3);
    const double scale = std::sqrt(config_.initial_temperature / temperature);
    for (std::size_t i = 0; i < atom_count_; ++i) {
        vx_[i] *= scale;
        vy_[i] *= scale;
        vz_[i] *= scale;
    }

    const double rlist = config_.cutoff + config_.skin;
    const double sphere = (4.0 / 3.0) * PI * rlist * rlist * rlist;
    const double estimate = 0.5 * config_.density * sphere;
    const double entries = static_cast<double>(atom_count_) * std::max(1.0, estimate);
    if (entries < static_cast<double>(std::numeric_limits<std::size_t>::max())) {
        neighbors_.reserve(static_cast<std::size_t>(entries * 1.05) + 1024);
    }

    wrapPositions();
    buildNeighborList();
}

int Simulation::cellIndex(std::size_t atom) const {
    int cx = static_cast<int>(x_[atom] * inverse_cell_x_);
    int cy = static_cast<int>(y_[atom] * inverse_cell_y_);
    int cz = static_cast<int>(z_[atom] * inverse_cell_z_);
    cx = std::min(std::max(cx, 0), cells_x_ - 1);
    cy = std::min(std::max(cy, 0), cells_y_ - 1);
    cz = std::min(std::max(cz, 0), cells_z_ - 1);
    return (cz * cells_y_ + cy) * cells_x_ + cx;
}

void Simulation::wrapPositions() {
    for (std::size_t i = 0; i < atom_count_; ++i) {
        x_[i] = wrapCoordinate(x_[i], box_x_);
        y_[i] = wrapCoordinate(y_[i], box_y_);
        z_[i] = wrapCoordinate(z_[i], box_z_);
    }
}

void Simulation::buildNeighborList() {
    neighbors_.clear();
    neighbor_offset_.resize(atom_count_ + 1);
    cell_head_.assign(static_cast<std::size_t>(cell_count_), -1);
    cell_next_.resize(atom_count_);

    for (int i = 0; i < static_cast<int>(atom_count_); ++i) {
        const int cell = cellIndex(static_cast<std::size_t>(i));
        cell_next_[i] = cell_head_[cell];
        cell_head_[cell] = i;
    }

    const double half_x = 0.5 * box_x_;
    const double half_y = 0.5 * box_y_;
    const double half_z = 0.5 * box_z_;

    for (int i = 0; i < static_cast<int>(atom_count_); ++i) {
        neighbor_offset_[i] = neighbors_.size();
        const int cell = cellIndex(static_cast<std::size_t>(i));
        const int begin = cell_neighbor_offset_[cell];
        const int end = cell_neighbor_offset_[cell + 1];

        for (int position = begin; position < end; ++position) {
            const int other_cell = cell_neighbors_[position];
            for (int j = cell_head_[other_cell]; j >= 0; j = cell_next_[j]) {
                if (j <= i) {
                    continue;
                }
                double dx = x_[i] - x_[j];
                double dy = y_[i] - y_[j];
                double dz = z_[i] - z_[j];
                std::int8_t sx = 0;
                std::int8_t sy = 0;
                std::int8_t sz = 0;

                if (dx > half_x) {
                    dx -= box_x_;
                    sx = -1;
                } else if (dx < -half_x) {
                    dx += box_x_;
                    sx = 1;
                }
                if (dy > half_y) {
                    dy -= box_y_;
                    sy = -1;
                } else if (dy < -half_y) {
                    dy += box_y_;
                    sy = 1;
                }
                if (dz > half_z) {
                    dz -= box_z_;
                    sz = -1;
                } else if (dz < -half_z) {
                    dz += box_z_;
                    sz = 1;
                }

                const double r2 = dx * dx + dy * dy + dz * dz;
                if (r2 <= list_cutoff2_) {
                    neighbors_.push_back(Neighbor{j, sx, sy, sz});
                }
            }
        }
    }

    neighbor_offset_[atom_count_] = neighbors_.size();
}

void Simulation::computeForces(double& potential, double& virial) {
    std::fill(fx_.begin(), fx_.end(), 0.0);
    std::fill(fy_.begin(), fy_.end(), 0.0);
    std::fill(fz_.begin(), fz_.end(), 0.0);

    double potential_total = 0.0;
    double virial_total = 0.0;
    const double epsilon = config_.epsilon;

    for (int i = 0; i < static_cast<int>(atom_count_); ++i) {
        double fx_i = 0.0;
        double fy_i = 0.0;
        double fz_i = 0.0;
        const int begin = static_cast<int>(neighbor_offset_[i]);
        const int end = static_cast<int>(neighbor_offset_[i + 1]);

        for (int position = begin; position < end; ++position) {
            const Neighbor& neighbor = neighbors_[position];
            const int j = neighbor.atom;
            const double dx = x_[i] - x_[j] + static_cast<double>(neighbor.sx) * box_x_;
            const double dy = y_[i] - y_[j] + static_cast<double>(neighbor.sy) * box_y_;
            const double dz = z_[i] - z_[j] + static_cast<double>(neighbor.sz) * box_z_;
            const double r2 = dx * dx + dy * dy + dz * dz;
            if (r2 >= cutoff2_) {
                continue;
            }

            const double r6 = r2 * r2 * r2;
            const double q = sigma6_ / r6;
            const double virial_pair = 48.0 * epsilon * q * (q - 0.5);
            const double force_factor = virial_pair / r2;

            fx_i += force_factor * dx;
            fy_i += force_factor * dy;
            fz_i += force_factor * dz;
            fx_[j] -= force_factor * dx;
            fy_[j] -= force_factor * dy;
            fz_[j] -= force_factor * dz;

            potential_total += 4.0 * epsilon * q * (q - 1.0);
            virial_total += virial_pair;
        }

        fx_[i] += fx_i;
        fy_[i] += fy_i;
        fz_[i] += fz_i;
    }

    potential = potential_total;
    virial = virial_total;
}

void Simulation::velocityKick(double half_dt) {
    for (std::size_t i = 0; i < atom_count_; ++i) {
        vx_[i] += half_dt * fx_[i];
        vy_[i] += half_dt * fy_[i];
        vz_[i] += half_dt * fz_[i];
    }
}

void Simulation::advancePositions(double dt) {
    for (std::size_t i = 0; i < atom_count_; ++i) {
        x_[i] += dt * vx_[i];
        y_[i] += dt * vy_[i];
        z_[i] += dt * vz_[i];
    }
}

double Simulation::kineticSum() const {
    double sum = 0.0;
    for (std::size_t i = 0; i < atom_count_; ++i) {
        sum += vx_[i] * vx_[i] + vy_[i] * vy_[i] + vz_[i] * vz_[i];
    }
    return sum;
}
