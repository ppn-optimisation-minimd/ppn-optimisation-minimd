#ifndef SOSIEMD_SIMULATION_HPP
#define SOSIEMD_SIMULATION_HPP

#include "config.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

class Simulation {
public:
    explicit Simulation(const Config& config);

    void initialize();
    void wrapPositions();
    void buildNeighborList();
    void computeForces(double& potential, double& virial);
    void velocityKick(double half_dt);
    void advancePositions(double dt);

    std::size_t atomCount() const { return atom_count_; }
    double volume() const { return volume_; }
    double kineticSum() const;

private:
    struct Neighbor {
        int atom;
        std::int8_t sx;
        std::int8_t sy;
        std::int8_t sz;
    };

    Config config_;
    std::size_t atom_count_ = 0;
    double box_x_ = 0.0;
    double box_y_ = 0.0;
    double box_z_ = 0.0;
    double volume_ = 0.0;
    double sigma6_ = 0.0;
    double cutoff2_ = 0.0;
    double list_cutoff2_ = 0.0;

    std::vector<double> x_;
    std::vector<double> y_;
    std::vector<double> z_;
    std::vector<double> vx_;
    std::vector<double> vy_;
    std::vector<double> vz_;
    std::vector<double> fx_;
    std::vector<double> fy_;
    std::vector<double> fz_;

    std::vector<Neighbor> neighbors_;
    std::vector<std::size_t> neighbor_offset_;

    int cells_x_ = 1;
    int cells_y_ = 1;
    int cells_z_ = 1;
    int cell_count_ = 1;
    double inverse_cell_x_ = 0.0;
    double inverse_cell_y_ = 0.0;
    double inverse_cell_z_ = 0.0;

    std::vector<int> cell_head_;
    std::vector<int> cell_next_;
    std::vector<int> cell_neighbor_offset_;
    std::vector<int> cell_neighbors_;

    void setupGeometry();
    void buildCellNeighborTable();
    int cellIndex(std::size_t atom) const;
};

#endif
