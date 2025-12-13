/**
 * @file Constants.h
 * @brief Physical and mathematical constants for the Kitaoka model
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <cmath>

namespace Kitaoka {

namespace Constants {

// Mathematical constants
constexpr double PI = 3.14159265358979323846;
constexpr double TWO_PI = 2.0 * PI;
constexpr double HALF_PI = PI / 2.0;
constexpr double DEG_TO_RAD = PI / 180.0;
constexpr double RAD_TO_DEG = 180.0 / PI;

// Tolerance for floating-point comparisons
constexpr double EPSILON = 1e-10;
constexpr double DISTANCE_EPSILON = 1e-6;  // mm

// Kitaoka model parameters (based on paper)
namespace Airway {

// Trachea parameters (human adult, in cm)
constexpr double TRACHEA_DIAMETER = 1.8;     // cm
constexpr double TRACHEA_LENGTH = 12.0;      // cm

// Branching parameters
constexpr double LENGTH_TO_DIAMETER_RATIO = 3.0;  // L/D ratio (paper default)
constexpr double MINIMUM_DIAMETER = 0.04;         // cm (terminal bronchiole)
constexpr double MAXIMUM_GENERATIONS = 23;        // Maximum branching generations

// Murray's law exponent - Paper uses n=2.8 based on morphometric data
// (theoretical minimum energy is n=3.0, but measured values are 2.4-2.9)
constexpr double MURRAY_EXPONENT = 2.8;

// Distance-to-length ratio limits (paper: 3.0 to 6.0)
constexpr double DISTANCE_TO_LENGTH_RATIO_MIN = 3.0;
constexpr double DISTANCE_TO_LENGTH_RATIO_MAX = 6.0;

// Rotation angle between successive bifurcations (paper: 90 degrees)
constexpr double ROTATION_ANGLE_DEG = 90.0;

// Volume-dividing ratio threshold (paper: 0.05)
constexpr double VOLUME_DIVIDING_THRESHOLD = 0.05;

// Flow threshold for terminal branches (paper: 0.00006 normalized)
constexpr double FLOW_THRESHOLD = 0.00006;

// Angle difference threshold for supplementary rule 4a (10 degrees)
constexpr double ANGLE_DIFFERENCE_THRESHOLD_DEG = 10.0;

// Diameter reduction factors (asymmetric branching) - derived from Murray's law
constexpr double MAJOR_DIAMETER_RATIO = 0.85;  // d_major / d_parent
constexpr double MINOR_DIAMETER_RATIO = 0.65;  // d_minor / d_parent

// Volume filling parameters
constexpr double HOMOTHETY_RATIO = 0.85;       // Volume reduction per generation
constexpr double DEFAULT_FLOW_DIVIDING_RATIO = 0.4; // r: ratio of smaller flow to parent (0 < r ≤ 0.5)

// Acinar parameters
constexpr double ACINAR_VOLUME = 0.2;          // cm³ (approximate)
constexpr double TOTAL_LUNG_VOLUME = 6388.0;   // cm³ (paper value)

} // namespace Airway

// Convert degrees to radians
constexpr double toRadians(double degrees) noexcept {
    return degrees * DEG_TO_RAD;
}

// Convert radians to degrees
constexpr double toDegrees(double radians) noexcept {
    return radians * RAD_TO_DEG;
}

} // namespace Constants

} // namespace Kitaoka

#endif // CONSTANTS_H
