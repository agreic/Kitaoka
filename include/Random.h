/**
 * @file Random.h
 * @brief Random number generation utilities
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#ifndef RANDOM_H
#define RANDOM_H

#include "Vector3D.h"
#include <random>
#include <cmath>

namespace Kitaoka {

class Random {
private:
    std::mt19937_64 engine_;
    std::uniform_real_distribution<double> uniform01_;
    std::normal_distribution<double> normal_;

public:
    // Constructor with optional seed
    explicit Random(uint64_t seed = std::random_device{}()) 
        : engine_(seed), uniform01_(0.0, 1.0), normal_(0.0, 1.0) {}

    // Seed the generator
    void seed(uint64_t s) {
        engine_.seed(s);
    }

    // Uniform random in [0, 1)
    double uniform() {
        return uniform01_(engine_);
    }

    // Uniform random in [min, max)
    double uniform(double min, double max) {
        return min + (max - min) * uniform01_(engine_);
    }

    // Normal (Gaussian) distribution
    double normal(double mean = 0.0, double stddev = 1.0) {
        return mean + stddev * normal_(engine_);
    }

    // Random integer in [min, max]
    int uniformInt(int min, int max) {
        std::uniform_int_distribution<int> dist(min, max);
        return dist(engine_);
    }

    // Random boolean with given probability
    bool bernoulli(double probability = 0.5) {
        return uniform01_(engine_) < probability;
    }

    // Random point in unit sphere
    Vector3D pointInUnitSphere() {
        while (true) {
            Vector3D p(uniform(-1.0, 1.0), uniform(-1.0, 1.0), uniform(-1.0, 1.0));
            if (p.lengthSquared() < 1.0) {
                return p;
            }
        }
    }

    // Random point on unit sphere surface
    Vector3D pointOnUnitSphere() {
        // Use Marsaglia method for uniform distribution
        double x1, x2, sq;
        do {
            x1 = uniform(-1.0, 1.0);
            x2 = uniform(-1.0, 1.0);
            sq = x1 * x1 + x2 * x2;
        } while (sq >= 1.0);

        double factor = 2.0 * std::sqrt(1.0 - sq);
        return Vector3D(x1 * factor, x2 * factor, 1.0 - 2.0 * sq);
    }

    // Random direction in a cone around a given direction
    Vector3D directionInCone(const Vector3D& direction, double halfAngle) {
        // Generate random direction in cone around Z-axis
        double cosTheta = uniform(std::cos(halfAngle), 1.0);
        double sinTheta = std::sqrt(1.0 - cosTheta * cosTheta);
        double phi = uniform(0.0, 2.0 * M_PI);

        Vector3D localDir(sinTheta * std::cos(phi), sinTheta * std::sin(phi), cosTheta);

        // Rotate to align with the given direction
        Vector3D zAxis(0.0, 0.0, 1.0);
        Vector3D axis = zAxis.cross(direction.normalized());
        
        if (axis.lengthSquared() < 1e-12) {
            // Direction is parallel to Z-axis
            return direction.z > 0 ? localDir : -localDir;
        }

        double angle = std::acos(std::clamp(zAxis.dot(direction.normalized()), -1.0, 1.0));
        axis.normalize();

        // Rodrigues' rotation formula
        double c = std::cos(angle);
        double s = std::sin(angle);
        return localDir * c + axis.cross(localDir) * s + 
               axis * (axis.dot(localDir) * (1.0 - c));
    }

    // Get the underlying engine (for advanced use)
    std::mt19937_64& engine() { return engine_; }
};

// Global random instance (thread-local for thread safety)
inline Random& globalRandom() {
    thread_local Random instance;
    return instance;
}

} // namespace Kitaoka

#endif // RANDOM_H
