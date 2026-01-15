/**
 * @file KitaokaParameters.h
 * @brief Parameters for the Kitaoka branching algorithm
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 * 
 * Based on: Kitaoka, Takaki, and Suki. "A three-dimensional model of the 
 * human airway tree." J. Appl. Physiol. 87(6): 2207-2217, 1999.
 */

#ifndef KITAOKAPARAMETERS_H
#define KITAOKAPARAMETERS_H

#include "Constants.h"
#include <cmath>
#include <algorithm>

namespace Kitaoka {

/**
 * @brief Configuration parameters for the Kitaoka airway tree generation algorithm
 * 
 * The algorithm uses the following key equations from the paper:
 * 
 * Eq. 2: Q' = (d')^n  (normalized flow-diameter relationship)
 * Eq. 3: d₀ⁿ = d₁ⁿ + d₂ⁿ  (diameter conservation)
 * Eq. 4: d₁ = d₀ * r^(1/n), d₂ = d₀ * (1-r)^(1/n)  (daughter diameters)
 * Eq. 6: cos(θ₁) = [1 + r^(4/n) - (1-r)^(4/n)] / [2 * r^(2/n)]
 *        cos(θ₂) = [1 + (1-r)^(4/n) - r^(4/n)] / [2 * (1-r)^(2/n)]
 * 
 * where:
 *   r = flow-dividing ratio (ratio of smaller flow to parent, 0 < r ≤ 0.5)
 *   n = diameter exponent (2.8 from morphometric data)
 *   d₁ = minor daughter diameter (smaller)
 *   d₂ = major daughter diameter (larger)
 *   θ₁ = minor daughter branching angle (larger angle)
 *   θ₂ = major daughter branching angle (smaller angle)
 */
struct KitaokaParameters {
    // ==================== Initial Airway Parameters ====================
    
    /// Initial diameter at the root (trachea) in cm
    double initialDiameter = Constants::Airway::TRACHEA_DIAMETER;
    
    /// Initial length at the root (trachea) in cm
    double initialLength = Constants::Airway::TRACHEA_LENGTH;
    
    /// Minimum branch diameter (termination criterion) in cm
    double minimumDiameter = Constants::Airway::MINIMUM_DIAMETER;
    
    /// Maximum generation number (safety limit)
    int maxGeneration = static_cast<int>(Constants::Airway::MAXIMUM_GENERATIONS);
    
    /// Flow rate threshold for terminal branches (normalized, paper: 0.00006)
    double flowThreshold = Constants::Airway::FLOW_THRESHOLD;

    // ==================== Branching Geometry ====================
    
    /// Initial length-to-diameter ratio (L/D), paper: 3.0
    double lengthToDiameterRatio = Constants::Airway::LENGTH_TO_DIAMETER_RATIO;
    
    /// Rotation angle between bifurcation planes (radians), paper: 90°
    double rotationAngle = Constants::toRadians(Constants::Airway::ROTATION_ANGLE_DEG);
    
    /// Lower limit of distance-to-length ratio (paper: 3.0)
    double distanceToLengthRatioMin = Constants::Airway::DISTANCE_TO_LENGTH_RATIO_MIN;
    
    /// Upper limit of distance-to-length ratio (paper: 6.0)
    double distanceToLengthRatioMax = Constants::Airway::DISTANCE_TO_LENGTH_RATIO_MAX;

    // ==================== Diameter Exponent (Murray's Law) ====================
    
    /// Diameter exponent n in Eq. 1-4
    /// Paper uses n=2.8 based on morphometric data from Raabe et al.
    /// Theoretical minimum energy (laminar flow) gives n=3.0
    double diameterExponent = Constants::Airway::MURRAY_EXPONENT;

    // ==================== Flow Division ====================
    
    /// Flow-dividing ratio r (ratio of smaller daughter flow to parent flow)
    /// Must satisfy 0 < r ≤ 0.5, paper uses volume-based calculation
    /// This is used when not using volume-based flow division
    double flowDividingRatio = Constants::Airway::DEFAULT_FLOW_DIVIDING_RATIO;
    
    /// Threshold for volume-dividing ratio (paper: 0.05)
    /// Used in supplementary rule 8a
    double volumeDividingThreshold = Constants::Airway::VOLUME_DIVIDING_THRESHOLD;
    
    /// Use fixed flow ratio instead of volume-based calculation
    /// When true, uses flowDividingRatio for all bifurcations (Weibel-style symmetric)
    bool useFixedFlowRatio = false;

    // ==================== Volume Filling ====================
    
    /// Enable volume-filling constraint (Rule 5: flow ∝ volume)
    bool useVolumeFilling = true;
    
    /// Minimum volume for termination (cm³)
    double minimumVolume = 0.001;

    // ==================== Supplementary Rules ====================
    
    /// Enable supplementary rule 4a (two-plane space division for asymmetric branching)
    bool enableRule4a = true;
    
    /// Enable supplementary rule 6a (angle correction for backward-extending regions)
    bool enableRule6a = true;
    
    /// Enable supplementary rule 7a (length correction based on distance-to-length ratio)
    bool enableRule7a = true;
    
    /// Enable supplementary rule 8a (rotation angle correction for small volume ratios)
    bool enableRule8a = true;
    
    /// Angle difference threshold for rule 4a (degrees, paper: 10°)
    double angleDifferenceThreshold = 10.0 * Constants::DEG_TO_RAD;  // 10 degrees in radians

    // ==================== Collision Detection ====================
    
    /// Enable branch collision avoidance
    bool enableCollisionAvoidance = true;
    
    /// Minimum separation between branches (fraction of diameter)
    double minSeparationFactor = 0.5;

    // ==================== Randomization ====================
    
    /// Add random variation to length-to-diameter ratio (paper suggests SD=0.3)
    bool randomizeLengthRatio = false;
    double lengthRatioSD = 0.3;
    
    /// Add random variation to rotation angle (paper suggests SD=5°)
    bool randomizeRotationAngle = false;
    double rotationAngleSD = Constants::toRadians(5.0);
    
    /// Random seed (0 = use random seed)
    uint64_t randomSeed = 0;

    // ==================== Validation ====================
    
    /// Validate and clamp parameters to reasonable ranges
    void validate() {
        // Clamp initial values
        initialDiameter = std::clamp(initialDiameter, 0.1, 5.0);
        initialLength = std::clamp(initialLength, 1.0, 20.0);
        minimumDiameter = std::clamp(minimumDiameter, 0.01, initialDiameter / 2.0);
        maxGeneration = std::clamp(maxGeneration, 1, 35);
        
        // Clamp geometry
        lengthToDiameterRatio = std::clamp(lengthToDiameterRatio, 1.0, 10.0);
        rotationAngle = std::clamp(rotationAngle, 0.0, Constants::PI);
        distanceToLengthRatioMin = std::clamp(distanceToLengthRatioMin, 1.0, 5.0);
        distanceToLengthRatioMax = std::clamp(distanceToLengthRatioMax, distanceToLengthRatioMin, 10.0);
        
        // Clamp diameter exponent (paper reports 2.4-2.9 range)
        diameterExponent = std::clamp(diameterExponent, 2.0, 4.0);
        
        // Clamp flow-dividing ratio (must be 0 < r ≤ 0.5 per paper)
        flowDividingRatio = std::clamp(flowDividingRatio, 0.01, 0.5);
        
        // Clamp volume threshold
        volumeDividingThreshold = std::clamp(volumeDividingThreshold, 0.01, 0.2);
    }

    // ==================== Presets ====================
    
    /// Default parameters based on Kitaoka paper's best configuration
    /// (Table 1: all supplementary rules, L/D=3.0, rotation=90°, 
    ///  distance-to-length 3.0-6.0, volume threshold=0.05)
    static KitaokaParameters defaultHuman() {
        KitaokaParameters params;
        params.validate();
        return params;
    }
    
    /// Symmetric branching (Weibel model-like, r=0.5)
    static KitaokaParameters symmetric() {
        KitaokaParameters params;
        params.flowDividingRatio = 0.5;  // Symmetric: equal flow division
        params.useFixedFlowRatio = true; // Use fixed ratio, not volume-based
        params.validate();
        return params;
    }
    
    /// Fast generation (fewer branches, lower resolution)
    static KitaokaParameters fast() {
        KitaokaParameters params;
        params.minimumDiameter = 0.1;
        params.maxGeneration = 15;
        params.enableCollisionAvoidance = false;
        params.enableRule4a = false;
        params.enableRule6a = false;
        params.enableRule7a = false;
        params.enableRule8a = false;
        params.validate();
        return params;
    }
    
    /// High resolution (more branches, slower)
    static KitaokaParameters highResolution() {
        return custom(0.02, 28);  // min diameter, max generation
    }

    /// Simple custom configuration
    static KitaokaParameters custom(double minDiameter, int maxGeneration) {
        KitaokaParameters params;
        params.minimumDiameter = minDiameter;
        params.maxGeneration = maxGeneration;
        params.validate();
        return params;
    }
    
    // ==================== Equation Helpers ====================
    
    /**
     * @brief Calculate daughter diameters from parent diameter and flow-dividing ratio
     * Based on Eq. 4: d₁ = d₀ * r^(1/n), d₂ = d₀ * (1-r)^(1/n)
     * @param parentDiameter Parent branch diameter
     * @param r Flow-dividing ratio (0 < r ≤ 0.5)
     * @return {minorDiameter, majorDiameter}
     */
    [[nodiscard]] std::pair<double, double> calculateDaughterDiameters(
        double parentDiameter, double r) const {
        double exp = 1.0 / diameterExponent;
        double minorDiam = parentDiameter * std::pow(r, exp);
        double majorDiam = parentDiameter * std::pow(1.0 - r, exp);
        return {minorDiam, majorDiam};
    }
    
    /**
     * @brief Calculate branching angles from flow-dividing ratio
     * Based on Eq. 6:
     *   cos(θ₁) = [1 + r^(4/n) - (1-r)^(4/n)] / [2 * r^(2/n)]
     *   cos(θ₂) = [1 + (1-r)^(4/n) - r^(4/n)] / [2 * (1-r)^(2/n)]
     * @param r Flow-dividing ratio (0 < r ≤ 0.5)
     * @return {minorAngle, majorAngle} in radians (minor has larger angle)
     */
    [[nodiscard]] std::pair<double, double> calculateBranchingAngles(double r) const {
        double n = diameterExponent;
        
        double r_4n = std::pow(r, 4.0 / n);
        double r_2n = std::pow(r, 2.0 / n);
        double omr_4n = std::pow(1.0 - r, 4.0 / n);  // (1-r)^(4/n)
        double omr_2n = std::pow(1.0 - r, 2.0 / n);  // (1-r)^(2/n)
        
        // θ₁ is angle of minor (smaller) daughter - larger angle
        double cos_theta1 = (1.0 + r_4n - omr_4n) / (2.0 * r_2n);
        // θ₂ is angle of major (larger) daughter - smaller angle
        double cos_theta2 = (1.0 + omr_4n - r_4n) / (2.0 * omr_2n);
        
        // Clamp to valid cosine range
        cos_theta1 = std::clamp(cos_theta1, -1.0, 1.0);
        cos_theta2 = std::clamp(cos_theta2, -1.0, 1.0);
        
        double theta1 = std::acos(cos_theta1);  // Minor angle (larger)
        double theta2 = std::acos(cos_theta2);  // Major angle (smaller)
        
        return {theta1, theta2};
    }
};

} // namespace Kitaoka

#endif // KITAOKAPARAMETERS_H
