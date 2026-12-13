#include "system.hpp"

#include <cmath>
#include <cstdint>

namespace {

// Générateur congruentiel de Park et Miller.
class Random {
public:
    explicit Random(std::int64_t seed) : state_(seed) {}

    double next() {
        state_ = (multiplier * state_) % modulus;
        return static_cast<double>(state_) / modulus;
    }

    // Cinq tirages jetés, le sixième est gardé.
    double nextComponent() {
        for (int n = 0; n < 5; ++n) next();
        return next();
    }

private:
    static constexpr std::int64_t multiplier = 16807;
    static constexpr std::int64_t modulus = 2147483647;
    std::int64_t state_;
};

Vec3 randomVelocity(std::int64_t seed) {
    Random random(seed);
    Vec3 v;
    v.x = random.nextComponent();
    v.y = random.nextComponent();
    v.z = random.nextComponent();
    return v;
}

void createAtoms(System& system, const Parameters& p, double halfCell) {
    const std::size_t count = std::size_t(4) * p.nx * p.ny * p.nz;
    system.x.reserve(count);
    system.v.reserve(count);
    const std::int64_t sitesX = 2 * p.nx, sitesY = 2 * p.ny, sitesZ = 2 * p.nz;
    for (std::int64_t k = 0; k < sitesZ; ++k)
        for (std::int64_t j = 0; j < sitesY; ++j)
            for (std::int64_t i = (j + k) % 2; i < sitesX; i += 2) {  // i + j + k pair
                system.x.push_back({i * halfCell, j * halfCell, k * halfCell});
                system.v.push_back(randomVelocity((k * sitesY + j) * sitesX + i + 1));
            }
    system.f.resize(count);
}

void removeMeanVelocity(System& system) {
    Vec3 sum;
    for (const Vec3& v : system.v) sum += v;
    const Vec3 mean = (1.0 / system.size()) * sum;
    for (Vec3& v : system.v) v -= mean;
}

void scaleToTemperature(System& system, double target) {
    const double current = sumVelocitySquared(system) / system.degreesOfFreedom();
    const double factor = std::sqrt(target / current);
    for (Vec3& v : system.v) v = factor * v;
}

}  // namespace

System createSystem(const Parameters& p) {
    const double cell = std::cbrt(4.0 / p.density);
    System system;
    system.box = {p.nx * cell, p.ny * cell, p.nz * cell};
    createAtoms(system, p, 0.5 * cell);
    removeMeanVelocity(system);
    scaleToTemperature(system, p.temperature);
    return system;
}

double sumVelocitySquared(const System& system) {
    double sum = 0;
    for (const Vec3& v : system.v) sum += dot(v, v);
    return sum;
}
