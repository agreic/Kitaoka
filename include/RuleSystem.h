/**
 * @file RuleSystem.h
 * @brief Rule system for Kitaoka airway tree generation algorithm
 * @author Aurimas Greicius
 * @date Jan 15, 2026
 * 
 * Implements all 9 basic rules and 4 supplementary rules from the Kitaoka paper:
 * "A three-dimensional model of the human airway tree." J. Appl. Physiol. 87(6): 2207-2217, 1999.
 */

#ifndef RULESYSTEM_H
#define RULESYSTEM_H

#include "Vector3D.h"
#include "BoundingBox.h"
#include "VolumeGrid.h"
#include "KitaokaParameters.h"
#include "Branch.h"
#include "Constants.h"
#include "Matrix3x3.h"
#include <array>
#include <memory>
#include <functional>
#include <algorithm>
#include <cmath>
#include <tuple>

// For compatibility with different C++ standards
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Kitaoka {

/**
 * @brief Rule configuration for enabling/disabling specific rules
 */
struct RuleConfig {
    // Basic Rules (1-9)
    bool enableRule1 = true;   // Dichotomous branching
    bool enableRule2 = true;   // Same branching plane
    bool enableRule3 = true;   // Flow conservation
    bool enableRule4 = true;   // Space-dividing plane
    bool enableRule5 = true;   // Flow-volume proportionality
    bool enableRule6 = true;   // Diameter and angle relationships
    bool enableRule7 = true;   // Length-to-diameter ratio
    bool enableRule8 = true;   // Rotation angle of branching planes
    bool enableRule9 = true;   // Termination conditions
    
    // Supplementary Rules (4a, 6a, 7a, 8a)
    bool enableRule4a = true;  // Two-plane space division
    bool enableRule6a = true;  // Angle correction for backward regions
    bool enableRule7a = true;  // Length correction based on distance-to-length
    bool enableRule8a = true;  // Rotation angle correction for small volumes
    
    // Rule parameters
    double angleDifferenceThreshold = 10.0;  // degrees, for Rule 4a
    double volumeDividingThreshold = 0.05;   // for Rule 8a
    double distanceToLengthRatioMin = 3.0;  // for Rule 7a
    double distanceToLengthRatioMax = 6.0;  // for Rule 7a
};

/**
 * @brief Bifurcation result containing all calculated parameters
 */
struct BifurcationResult {
    // Daughter branch parameters
    double minorDiameter;
    double majorDiameter;
    double minorAngle;      // radians
    double majorAngle;      // radians
    Vector3D minorDirection;
    Vector3D majorDirection;
    
    // Region information
    BoundingBox minorRegion;
    BoundingBox majorRegion;
    double minorVolume;
    double majorVolume;
    double volumeRatio;
    
    // Plane information
    Vector3D branchingPlaneNormal;
    double rotationAngle;
    
    // Termination flags
    bool shouldTerminateMinor;
    bool shouldTerminateMajor;
    std::string terminationReason;
};

/**
 * @brief Implements all rules from the Kitaoka paper
 */
class RuleSystem {
private:
    RuleConfig config_;
    const KitaokaParameters* params_;
    std::unique_ptr<VolumeGrid> volumeGrid_;
    const LungVolume* lungVolume_;  // Reserved for future use

public:
    explicit RuleSystem(const KitaokaParameters& params, const LungVolume& lungVolume)
        : params_(&params), lungVolume_(&lungVolume) {
        updateConfig();
        volumeGrid_ = std::make_unique<VolumeGrid>(lungVolume);
    }

    // Getters and setters
    [[nodiscard]] const RuleConfig& getConfig() const { return config_; }
    void setParameters(const KitaokaParameters& params) {
        params_ = &params;
        updateConfig();
    }
    
    [[nodiscard]] const KitaokaParameters& getParameters() const { return *params_; }

    [[nodiscard]] bool isRuleEnabled(int ruleNumber) const {
        switch (ruleNumber) {
            case 1: return config_.enableRule1;
            case 2: return config_.enableRule2;
            case 3: return config_.enableRule3;
            case 4: return config_.enableRule4;
            case 5: return config_.enableRule5;
            case 6: return config_.enableRule6;
            case 7: return config_.enableRule7;
            case 8: return config_.enableRule8;
            case 9: return config_.enableRule9;
            default: return false;
        }
    }

    [[nodiscard]] bool isSupplementaryRuleEnabled(char rule) const {
        switch (rule) {
            case '4': return config_.enableRule4a;
            case '6': return config_.enableRule6a;
            case '7': return config_.enableRule7a;
            case '8': return config_.enableRule8a;
            default: return false;
        }
    }

    void enableRule(int ruleNumber, bool enable = true) {
        switch (ruleNumber) {
            case 1: config_.enableRule1 = enable; break;
            case 2: config_.enableRule2 = enable; break;
            case 3: config_.enableRule3 = enable; break;
            case 4: config_.enableRule4 = enable; break;
            case 5: config_.enableRule5 = enable; break;
            case 6: config_.enableRule6 = enable; break;
            case 7: config_.enableRule7 = enable; break;
            case 8: config_.enableRule8 = enable; break;
            case 9: config_.enableRule9 = enable; break;
        }
    }

    void enableSupplementaryRule(char rule, bool enable = true) {
        switch (rule) {
            case '4': config_.enableRule4a = enable; break;
            case '6': config_.enableRule6a = enable; break;
            case '7': config_.enableRule7a = enable; break;
            case '8': config_.enableRule8a = enable; break;
        }
    }

    /**
     * @brief Apply all rules to generate bifurcation from parent branch
     * @param parent Parent branch
     * @param parentRegion Region supplied by parent
     * @param parentFlowRate Flow rate in parent
     * @param parentPlaneNormal Normal of parent branching plane
     * @return Complete bifurcation result
     */
    [[nodiscard]] BifurcationResult applyAllRules(
        const BranchPtr& parent,
        const BoundingBox& parentRegion,
        double parentFlowRate,
        const Vector3D& parentPlaneNormal) const {

        BifurcationResult result;
        
        // Initialize with default values
        result.minorDiameter = result.majorDiameter = parent->diameter * 0.5;
        result.minorAngle = result.majorAngle = Constants::HALF_PI;
        result.branchingPlaneNormal = parentPlaneNormal;
        result.rotationAngle = Constants::HALF_PI;
        result.shouldTerminateMinor = result.shouldTerminateMajor = false;

        // Rule 1: Dichotomous branching (always enabled in this implementation)
        if (config_.enableRule1) {
            // This is implicit - we always create two daughter branches
        }

        // Rule 2: Same branching plane
        if (config_.enableRule2) {
            // All calculations happen in the same plane
        }

        // Rule 3: Flow conservation
        if (config_.enableRule3) {
            // Flow will be divided between daughters
        }

        // Rule 4: Space-dividing plane
        if (config_.enableRule4) {
            Vector3D parentDir = parent->direction();
            Vector3D splitNormal = parentDir.cross(parentPlaneNormal).normalized();
            VolumeGrid::SpaceDividingPlane spacePlane(parentRegion.center(), splitNormal);
            
            auto [region1, region2] = volumeGrid_->divideRegion(parentRegion, spacePlane);
            result.minorRegion = region1;
            result.majorRegion = region2;
            
            result.minorVolume = volumeGrid_->calculateVolume(region1);
            result.majorVolume = volumeGrid_->calculateVolume(region2);
            double totalVolume = result.minorVolume + result.majorVolume;
            
            // Only set volume ratio if using volume filling
            if (params_->useVolumeFilling && totalVolume > 1e-10) {
                result.volumeRatio = std::min(result.minorVolume, result.majorVolume) / totalVolume;
            } else if (!params_->useVolumeFilling) {
                // When not using volume filling, don't set volume ratio here
                // Let Rule 5 handle the flow ratio
                result.volumeRatio = 0.5;  // Default, will be overridden
            } else {
                result.volumeRatio = 0.5;  // Fallback
            }
        }

        // Rule 5: Flow-volume proportionality
        double flowRatio = 0.5;  // Default
        if (config_.enableRule5 && params_->useVolumeFilling) {
            flowRatio = result.volumeRatio;
        } else if (params_->useFixedFlowRatio) {
            flowRatio = params_->flowDividingRatio;
        }
        
        // Ensure 0 < r ≤ 0.5
        if (flowRatio > 0.5) flowRatio = 1.0 - flowRatio;
        flowRatio = std::max(flowRatio, 0.01);

        // Rule 6: Diameter and angle relationships
        if (config_.enableRule6) {
            std::tie(result.minorDiameter, result.majorDiameter) = 
                params_->calculateDaughterDiameters(parent->diameter, flowRatio);
            std::tie(result.minorAngle, result.majorAngle) = 
                params_->calculateBranchingAngles(flowRatio);
        }

        // Supplementary Rule 4a: Two-plane space division
        if (config_.enableRule4a) {
            // Check if angle difference would be large with current flow ratio
            double currentMinor, currentMajor;
            std::tie(currentMinor, currentMajor) = 
                params_->calculateBranchingAngles(flowRatio);
            double currentAngleDiff = std::abs(currentMinor - currentMajor);
            
            if (currentAngleDiff >= config_.angleDifferenceThreshold) {
                Vector3D parentDir = parent->direction();
                auto [newRegion1, newRegion2, newVolumeRatio] = 
                    volumeGrid_->applyRule4a(parentRegion, parentDir, 
                                           result.minorAngle, result.majorAngle, 
                                           parentPlaneNormal);
                
                result.minorRegion = newRegion1;
                result.majorRegion = newRegion2;
                result.minorVolume = volumeGrid_->calculateVolume(newRegion1);
                result.majorVolume = volumeGrid_->calculateVolume(newRegion2);
                
                double newFlowRatio = newVolumeRatio;
                if (newFlowRatio > 0.5) newFlowRatio = 1.0 - newFlowRatio;
                newFlowRatio = std::max(newFlowRatio, 0.01);
                
                std::tie(result.minorDiameter, result.majorDiameter) = 
                    params_->calculateDaughterDiameters(parent->diameter, newFlowRatio);
                std::tie(result.minorAngle, result.majorAngle) = 
                    params_->calculateBranchingAngles(newFlowRatio);
                
                result.volumeRatio = newVolumeRatio;
                flowRatio = newFlowRatio;
            }
        }

        // Supplementary Rule 6a: Angle correction for backward-extending regions
        if (config_.enableRule6a) {
            result.minorAngle = applyRule6a(result.minorRegion, parent->direction(), result.minorAngle);
            result.majorAngle = applyRule6a(result.majorRegion, parent->direction(), result.majorAngle);
        }

        // Rule 7: Length-to-diameter ratio
        if (config_.enableRule7) {
            // Length will be calculated when creating branches
        }

        // Supplementary Rule 7a: Length correction based on distance-to-length ratio
        if (config_.enableRule7a) {
            // Will be applied during branch creation
        }

        // Rule 8: Rotation angle of branching planes
        if (config_.enableRule8) {
            result.rotationAngle = params_->rotationAngle;
        }

        // Supplementary Rule 8a: Rotation angle correction for small volume ratios
        if (config_.enableRule8a) {
            result.rotationAngle = applyRule8a(parentFlowRate, result.volumeRatio, 
                                              result.rotationAngle, parentRegion, 
                                              parent->direction(), parentPlaneNormal);
        }

        // Calculate daughter directions
        Vector3D newPlaneNormal = calculateNewPlaneNormal(parent->direction(), 
                                                          parentPlaneNormal, 
                                                          result.rotationAngle);
        result.branchingPlaneNormal = newPlaneNormal;
        
        std::tie(result.minorDirection, result.majorDirection) = 
            calculateDaughterDirections(parent->direction(), result.minorAngle, 
                                        result.majorAngle, newPlaneNormal);

        // Rule 9: Termination conditions
        if (config_.enableRule9) {
            double minorFlow = parentFlowRate * flowRatio;
            double majorFlow = parentFlowRate * (1.0 - flowRatio);
            
            result.shouldTerminateMinor = shouldTerminate(minorFlow, result.minorDiameter, 
                                                          result.minorRegion, parent->distalPoint, 
                                                          result.minorDirection);
            result.shouldTerminateMajor = shouldTerminate(majorFlow, result.majorDiameter, 
                                                          result.majorRegion, parent->distalPoint, 
                                                          result.majorDirection);
            
            if (result.shouldTerminateMinor || result.shouldTerminateMajor) {
                result.terminationReason = "Rule 9: Flow rate or boundary exceeded";
            }
        }

        return result;
    }

private:
    void updateConfig() {
        config_.angleDifferenceThreshold = Constants::toRadians(params_->angleDifferenceThreshold);
        config_.volumeDividingThreshold = params_->volumeDividingThreshold;
        config_.distanceToLengthRatioMin = params_->distanceToLengthRatioMin;
        config_.distanceToLengthRatioMax = params_->distanceToLengthRatioMax;
    }

    [[nodiscard]] double applyRule6a(const BoundingBox& region, const Vector3D& parentDir, 
                                     double angle) const {
        // Calculate volume-bisecting angle
        double volumeBisectingAngle = volumeGrid_->calculateVolumeBisectingAngle(region, parentDir);
        
        // If calculated angle is smaller than volume-bisecting angle, correct it
        if (angle < volumeBisectingAngle) {
            angle = (volumeBisectingAngle + angle) * 0.5;
            angle = std::min(angle, Constants::HALF_PI);
        }
        
        return angle;
    }

    [[nodiscard]] double applyRule8a(double flowRate, double volumeRatio, double rotationAngle,
                                     const BoundingBox& region, const Vector3D& parentDir,
                                     const Vector3D& planeNormal) const {
        
        double threshold = config_.volumeDividingThreshold;
        if (flowRate < 1.5 * params_->flowThreshold) {
            threshold = 0.35;
        }

        if (volumeRatio >= threshold) {
            return rotationAngle;
        }

        // Try different rotation angles to find one that gives acceptable volume ratio
        double step = Constants::toRadians(9.0);
        double bestRatio = volumeRatio;
        double bestAngle = rotationAngle;

        for (int sign : {1, -1}) {
            for (int i = 1; i <= 10; ++i) {
                double testAngle = rotationAngle + sign * i * step;
                Vector3D testNormal = calculateNewPlaneNormal(parentDir, planeNormal, testAngle);
                
                // Test volume division with new angle
                Vector3D splitNormal = parentDir.cross(testNormal).normalized();
                VolumeGrid::SpaceDividingPlane testPlane(region.center(), splitNormal);
                auto [region1, region2] = volumeGrid_->divideRegion(region, testPlane);
                
                double vol1 = volumeGrid_->calculateVolume(region1);
                double vol2 = volumeGrid_->calculateVolume(region2);
                double total = vol1 + vol2;
                
                if (total > 1e-10) {
                    double testRatio = std::min(vol1, vol2) / total;
                    if (testRatio >= threshold) {
                        return testAngle;
                    }
                    if (testRatio > bestRatio) {
                        bestRatio = testRatio;
                        bestAngle = testAngle;
                    }
                }
            }
        }

        return bestAngle;
    }

    [[nodiscard]] bool shouldTerminate(double flowRate, double diameter, 
                                       const BoundingBox& region, const Vector3D& startPoint,
                                       const Vector3D& direction) const {
        // Check flow rate threshold
        if (flowRate < params_->flowThreshold) {
            return true;
        }
        
        // Check diameter threshold
        if (diameter < params_->minimumDiameter) {
            return true;
        }
        
        // Check if branch would extend beyond its region
        double length = diameter * params_->lengthToDiameterRatio;
        Vector3D endPoint = startPoint + direction * length;
        
        if (volumeGrid_->branchExtendsBeyondRegion(startPoint, endPoint, region)) {
            return true;
        }
        
        return false;
    }

    [[nodiscard]] Vector3D calculateNewPlaneNormal(const Vector3D& parentDir,
                                                    const Vector3D& oldPlaneNormal,
                                                    double rotationAngle) const {
        Matrix3x3 rotation = Matrix3x3::rotationAxis(parentDir, rotationAngle);
        return (rotation * oldPlaneNormal).normalized();
    }

    [[nodiscard]] std::pair<Vector3D, Vector3D> calculateDaughterDirections(
        const Vector3D& parentDir, double minorAngle, double majorAngle,
        const Vector3D& planeNormal) const {
        
        Matrix3x3 minorRotation = Matrix3x3::rotationAxis(planeNormal, minorAngle);
        Vector3D minorDir = (minorRotation * parentDir).normalized();

        Matrix3x3 majorRotation = Matrix3x3::rotationAxis(planeNormal, -majorAngle);
        Vector3D majorDir = (majorRotation * parentDir).normalized();

        return {minorDir, majorDir};
    }
};

} // namespace Kitaoka

#endif // RULESYSTEM_H