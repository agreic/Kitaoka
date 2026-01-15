/**
 * @file VolumeGrid.h
 * @brief Grid-based volume detection for Kitaoka algorithm
 * @author Aurimas Greicius
 * @date Jan 15, 2026
 * 
 * Implements the volume calculation method described in the Kitaoka paper:
 * "The volume of a daughter region is calculated as follows. Suppose the 
 * parent region is given. The x, y, and z coordinates of the parent region 
 * occupied in the 3D space are determined. Next, a rectangular space including 
 * the entire parent region is set up and divided into small rectangles with 
 * sides that are 20 times smaller than those of the embedding rectangle."
 */

#ifndef VOLUMEGRID_H
#define VOLUMEGRID_H

#include "Vector3D.h"
#include "BoundingBox.h"
#include "LungVolume.h"
#include "Matrix3x3.h"
#include "Constants.h"
#include <vector>
#include <array>
#include <memory>
#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>

// For compatibility with different C++ standards
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Kitaoka {

/**
 * @brief Grid-based volume detection system for the Kitaoka algorithm
 * 
 * This class implements the volume calculation method from the paper,
 * using a grid-based approach with 20x subdivision for accurate volume
 * estimation and space-filling optimization.
 */
class VolumeGrid {
public:
    /**
     * @brief Grid cell representing a small volume element
     */
    struct GridCell {
        Vector3D center;
        Vector3D size;
        bool inside;
        double volume;
        
        GridCell() = default;
        GridCell(const Vector3D& c, const Vector3D& s) 
            : center(c), size(s), inside(false), volume(s.x * s.y * s.z) {}
    };

    /**
     * @brief Space-dividing plane for region subdivision
     */
    struct SpaceDividingPlane {
        Vector3D point;      // Point on plane
        Vector3D normal;     // Plane normal (unit vector)
        
        SpaceDividingPlane(const Vector3D& p, const Vector3D& n) 
            : point(p), normal(n.normalized()) {}
        
        // Distance from point to plane (positive on one side, negative on other)
        double distance(const Vector3D& p) const {
            return (p - point).dot(normal);
        }
        
        // Check which side of plane a point is on
        bool side(const Vector3D& p) const {
            return distance(p) >= 0.0;
        }
    };

    /**
     * @brief Volume-bisecting plane for rule 6a
     */
    struct VolumeBisectingPlane : public SpaceDividingPlane {
        double volumeRatio;  // Ratio of volumes on each side
        
        VolumeBisectingPlane(const Vector3D& p, const Vector3D& n, double ratio)
            : SpaceDividingPlane(p, n), volumeRatio(ratio) {}
    };

private:
    static constexpr int GRID_SUBDIVISION = 20;  // Paper: 20 times smaller
    static constexpr int MIN_SAMPLES = 8;        // Minimum samples for estimation
    static constexpr int MAX_SAMPLES = 20;       // Maximum samples for high accuracy
    
    BoundingBox bounds_;
    Vector3D cellSize_;
    std::vector<std::vector<std::vector<GridCell>>> grid_;
    const LungVolume* lungVolume_;
    bool initialized_;

public:
    explicit VolumeGrid(const LungVolume& volume) 
        : lungVolume_(&volume), initialized_(false) {
        bounds_ = volume.getBounds();
        initializeGrid();
    }

    // Getters
    [[nodiscard]] const BoundingBox& getBounds() const { return bounds_; }
    [[nodiscard]] const Vector3D& getCellSize() const { return cellSize_; }
    [[nodiscard]] bool isInitialized() const { return initialized_; }

    /**
     * @brief Calculate volume within a bounding box using grid sampling
     * @param box Bounding box to sample
     * @param samples Number of samples per dimension (optional, auto-calculated)
     * @return Estimated volume
     */
    [[nodiscard]] double calculateVolume(const BoundingBox& box, int samples = -1) const {
        if (samples <= 0) {
            // Auto-calculate samples based on box size relative to cell size
            Vector3D boxSize = box.max() - box.min();
            samples = std::max(MIN_SAMPLES, std::min(MAX_SAMPLES, 
                static_cast<int>(std::ceil(boxSize.x / cellSize_.x))));
        }

        int insideCount = 0;
        int totalCount = samples * samples * samples;

        Vector3D step = (box.max() - box.min()) / static_cast<double>(samples);

        for (int i = 0; i < samples; ++i) {
            for (int j = 0; j < samples; ++j) {
                for (int k = 0; k < samples; ++k) {
                    Vector3D point = box.min() + Vector3D(
                        (i + 0.5) * step.x, 
                        (j + 0.5) * step.y, 
                        (k + 0.5) * step.z);
                    
                    if (lungVolume_->contains(point)) {
                        insideCount++;
                    }
                }
            }
        }

        double fraction = static_cast<double>(insideCount) / static_cast<double>(totalCount);
        return box.volume() * fraction;
    }

    /**
     * @brief Divide region using a space-dividing plane (Rule 4)
     * @param region Parent region to divide
     * @param plane Space-dividing plane
     * @return Pair of daughter regions and volume ratio
     */
    [[nodiscard]] std::pair<BoundingBox, BoundingBox> divideRegion(
        const BoundingBox& region, const SpaceDividingPlane& plane) const {
        
        // Use the plane point directly for the split - this preserves asymmetry
        Vector3D splitPoint = plane.point;

        // However, ensure the split point is within the region bounds
        Vector3D regionMin = region.min();
        Vector3D regionMax = region.max();
        
        // Clamp split point to be within region
        for (int i = 0; i < 3; ++i) {
            if (splitPoint[i] < regionMin[i]) splitPoint[i] = regionMin[i];
            if (splitPoint[i] > regionMax[i]) splitPoint[i] = regionMax[i];
        }

        // Subdivide the region using the actual plane position
        return subdivideAlongPlane(region, plane.normal, splitPoint);
    }

    /**
     * @brief Apply Rule 4a: two-plane space division for asymmetric branching
     * @param region Parent region
     * @param parentDir Parent branch direction
     * @param minorAngle Minor daughter branching angle
     * @param majorAngle Major daughter branching angle
     * @param planeNormal Branching plane normal
     * @return New regions and volume ratio
     */
    [[nodiscard]] std::tuple<BoundingBox, BoundingBox, double> applyRule4a(
        const BoundingBox& region, const Vector3D& parentDir,
        double minorAngle, double majorAngle, const Vector3D& planeNormal) const {

        // Calculate angle difference for asymmetric division
        double angleDifference = std::abs(minorAngle - majorAngle);
        
        // For Rule 4a: when angle difference is large (> 10°), use two-plane space division
        // This creates asymmetric regions based on the branching angles
        double angleDiffThreshold = Constants::toRadians(10.0);
        
        BoundingBox region1, region2;
        
        if (angleDifference > angleDiffThreshold) {
            // Asymmetric two-plane division for large angle differences
            double bisectorAngle = (minorAngle + majorAngle) * 0.5;
            
            // Create asymmetric offset based on which branch has larger angle
            double offsetFactor = (angleDifference - angleDiffThreshold) / (Constants::PI - angleDiffThreshold);
            if (minorAngle > majorAngle) {
                offsetFactor = -offsetFactor;  // Minor branch gets larger space
            }
            
            // First plane: perpendicular to branching plane, offset from center
            Vector3D offsetPoint = region.center() + planeNormal * (region.size().x * offsetFactor * 0.3);
            SpaceDividingPlane plane1(offsetPoint, planeNormal);
            
            // Second plane: contains parent, rotated based on angle bisector
            Matrix3x3 rotation = Matrix3x3::rotationAxis(planeNormal, bisectorAngle * 0.5);
            Vector3D adjustedDir = rotation * parentDir;
            SpaceDividingPlane plane2(region.center(), adjustedDir.cross(planeNormal).normalized());
            
            // Apply two-plane division
            auto [temp1, temp2] = divideRegion(region, plane1);
            
            // Further divide the larger region
            double vol1 = calculateVolume(temp1);
            double vol2 = calculateVolume(temp2);
            region1 = vol1 > vol2 ? temp1 : temp2;
            region2 = vol1 > vol2 ? temp2 : temp1;
            
            // Apply second plane to larger region
            auto [subRegion1, subRegion2] = divideRegion(region1, plane2);
            
            // Choose the sub-region that creates proper asymmetry
            double subVol1 = calculateVolume(subRegion1);
            double subVol2 = calculateVolume(subRegion2);
            
            if (subVol1 > subVol2) {
                region1 = subRegion1;
            } else {
                region1 = subRegion2;
            }
        } else {
            // Simple symmetric division for small angle differences
            SpaceDividingPlane plane(region.center(), planeNormal);
            auto [r1, r2] = divideRegion(region, plane);
            region1 = r1;
            region2 = r2;
        }
        
        // Calculate final volumes and ratio
        double vol1 = calculateVolume(region1);
        double vol2 = calculateVolume(region2);
        double total = vol1 + vol2;
        
        if (total < 1e-10) {
            total = region.volume();
            vol1 = vol2 = total * 0.5;
        }

        double volumeRatio = std::min(vol1, vol2) / total;
        return {region1, region2, volumeRatio};
    }

    /**
     * @brief Create volume-bisecting plane for Rule 6a
     * @param region Region to bisect
     * @param parentDir Parent branch direction
     * @param planeNormal Branching plane normal
     * @return Volume-bisecting plane
     */
    [[nodiscard]] VolumeBisectingPlane createVolumeBisectingPlane(
        const BoundingBox& region, const Vector3D& /* parentDir */, 
        const Vector3D& planeNormal) const {
        
        // Find the plane that divides the region into equal volumes
        // This is done by binary search along the plane normal direction
        
        Vector3D regionCenter = region.center();
        Vector3D searchDir = planeNormal;
        
        double minDist = -region.size().length();
        double maxDist = region.size().length();
        double targetVolume = calculateVolume(region) * 0.5;
        
        // Binary search for equal volume division
        for (int iter = 0; iter < 20; ++iter) {
            double midDist = (minDist + maxDist) * 0.5;
            Vector3D testPoint = regionCenter + searchDir * midDist;
            SpaceDividingPlane testPlane(testPoint, planeNormal);
            
            auto [region1, region2] = divideRegion(region, testPlane);
            double vol1 = calculateVolume(region1);
            
            if (vol1 < targetVolume) {
                minDist = midDist;
            } else {
                maxDist = midDist;
            }
        }
        
        Vector3D bisectPoint = regionCenter + searchDir * ((minDist + maxDist) * 0.5);
        double volumeRatio = 0.5;  // By definition, volume-bisecting plane divides equally
        
        return VolumeBisectingPlane(bisectPoint, planeNormal, volumeRatio);
    }

    /**
     * @brief Calculate volume-bisecting angle for Rule 6a
     * @param region Region supplied by branch
     * @param parentDir Parent branch direction
     * @return Volume-bisecting angle in radians
     */
    [[nodiscard]] double calculateVolumeBisectingAngle(
        const BoundingBox& region, const Vector3D& parentDir) const {
        
        // Create volume-bisecting plane
        Vector3D planeNormal = findPerpendicular(parentDir);
        VolumeBisectingPlane bisectPlane = createVolumeBisectingPlane(region, parentDir, planeNormal);
        
        // Calculate angle between parent direction and the offset from center to bisecting plane
        Vector3D toPlane = bisectPlane.point - region.center();
        
        // If the bisecting plane is exactly at center, angle is 0
        // If it's offset perpendicular to parent direction, angle approaches π/2
        if (toPlane.lengthSquared() < 1e-10) {
            return 0.0;
        }
        
        // Project the offset onto direction perpendicular to parent
        Vector3D perpOffset = toPlane - parentDir * parentDir.dot(toPlane);
        double offsetMag = perpOffset.length();
        double regionMag = region.size().length();
        
        // Normalize to get angle (0 to π/2)
        double normalizedOffset = std::min(offsetMag / regionMag, 1.0);
        double angle = std::asin(normalizedOffset) * 0.5;  // Scale down to ensure < π/2
        
        return angle;
    }

    /**
     * @brief Check if a branch extends beyond its region (Rule 9)
     * @param start Branch start point
     * @param end Branch end point
     * @param region Region supplied by branch
     * @return True if branch extends beyond region
     */
    [[nodiscard]] bool branchExtendsBeyondRegion(
        const Vector3D& start, const Vector3D& end, const BoundingBox& region) const {
        
        // Check if end point is outside region
        if (!region.contains(end)) {
            return true;
        }
        
        // Check if any point along the branch is outside lung volume
        int samples = 10;
        Vector3D step = (end - start) / static_cast<double>(samples);
        
        for (int i = 1; i <= samples; ++i) {
            Vector3D point = start + step * i;
            if (!lungVolume_->contains(point)) {
                return true;
            }
        }
        
        return false;
    }

    /**
     * @brief Calculate distance-to-length ratio for Rule 7a
     * @param start Branch start point
     * @param direction Branch direction (normalized)
     * @param length Branch length
     * @return Distance-to-length ratio
     */
    [[nodiscard]] double calculateDistanceToLengthRatio(
        const Vector3D& start, const Vector3D& direction, double length) const {
        
        // Find intersection with lung boundary
        // Vector3D end = start + direction * length;  // Not directly used
        
        // Binary search for boundary intersection
        double lo = length, hi = length * 2.0;
        
        // Expand search range if needed
        while (hi < 100.0 && lungVolume_->contains(start + direction * hi)) {
            hi *= 2.0;
        }
        
        // Binary search for boundary
        for (int i = 0; i < 25; ++i) {
            double mid = (lo + hi) * 0.5;
            Vector3D testPoint = start + direction * mid;
            
            if (lungVolume_->contains(testPoint)) {
                lo = mid;
            } else {
                hi = mid;
            }
        }
        
        double distanceToBoundary = lo;
        return distanceToBoundary / length;
    }

private:
    void initializeGrid() {
        Vector3D boundsSize = bounds_.max() - bounds_.min();
        cellSize_ = boundsSize / static_cast<double>(GRID_SUBDIVISION);
        
        // Initialize grid cells
        int cellsX = GRID_SUBDIVISION;
        int cellsY = GRID_SUBDIVISION;
        int cellsZ = GRID_SUBDIVISION;
        
        grid_.resize(cellsX);
        for (int i = 0; i < cellsX; ++i) {
            grid_[i].resize(cellsY);
            for (int j = 0; j < cellsY; ++j) {
                grid_[i][j].resize(cellsZ);
                for (int k = 0; k < cellsZ; ++k) {
                    Vector3D cellCenter = bounds_.min() + Vector3D(
                        (i + 0.5) * cellSize_.x,
                        (j + 0.5) * cellSize_.y,
                        (k + 0.5) * cellSize_.z);
                    
                    grid_[i][j][k] = GridCell(cellCenter, cellSize_);
                    grid_[i][j][k].inside = lungVolume_->contains(cellCenter);
                }
            }
        }
        
        initialized_ = true;
    }

    [[nodiscard]] std::pair<BoundingBox, BoundingBox> subdivideAlongPlane(
        const BoundingBox& region, const Vector3D& planeNormal, 
        const Vector3D& splitPoint) const {
        
        // Find the axis most aligned with the plane normal
        int axis = 0;
        double maxDot = std::abs(planeNormal.x);
        if (std::abs(planeNormal.y) > maxDot) { axis = 1; maxDot = std::abs(planeNormal.y); }
        if (std::abs(planeNormal.z) > maxDot) { axis = 2; }

        Vector3D min1 = region.min();
        Vector3D max1 = region.max();
        Vector3D min2 = region.min();
        Vector3D max2 = region.max();

        // Split along the chosen axis at the split point
        switch (axis) {
            case 0: // X-axis
                max1.x = splitPoint.x;
                min2.x = splitPoint.x;
                break;
            case 1: // Y-axis
                max1.y = splitPoint.y;
                min2.y = splitPoint.y;
                break;
            case 2: // Z-axis
                max1.z = splitPoint.z;
                min2.z = splitPoint.z;
                break;
        }

        return {BoundingBox(min1, max1), BoundingBox(min2, max2)};
    }

    [[nodiscard]] Vector3D findPerpendicular(const Vector3D& v) const {
        if (std::abs(v.z) < 0.9) {
            return v.cross(Vector3D::unitZ()).normalized();
        } else {
            return v.cross(Vector3D::unitX()).normalized();
        }
    }
};

} // namespace Kitaoka

#endif // VOLUMEGRID_H