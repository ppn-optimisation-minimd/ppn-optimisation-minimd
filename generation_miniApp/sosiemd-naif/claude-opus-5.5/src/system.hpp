// État du système : boîte périodique, positions, vitesses et forces (masse 1).
#pragma once

#include "parameters.hpp"
#include "vec3.hpp"

#include <vector>

struct System {
    Vec3 box;             // longueurs de la boîte [0, box)
    std::vector<Vec3> x;  // positions
    std::vector<Vec3> v;  // vitesses
    std::vector<Vec3> f;  // forces

    int size() const { return static_cast<int>(x.size()); }
    double volume() const { return box.x * box.y * box.z; }
    double degreesOfFreedom() const { return 3.0 * size() - 3.0; }
};

// Réseau cubique à faces centrées et vitesses initiales.
System createSystem(const Parameters& params);

double sumVelocitySquared(const System& system);
