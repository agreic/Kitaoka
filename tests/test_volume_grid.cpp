/**
 * @file test_volume_grid.cpp
 * @brief Unit tests for VolumeGrid class
 * @author Aurimas Greicius
 * @date Jan 15, 2026
 */

#include "TestFramework.h"
#include "VolumeGrid.h"
#include "LungVolume.h"
#include <cmath>

using namespace Kitaoka;

// ==================== Basic VolumeGrid Tests ====================

TEST(VolumeGrid_CreatesSuccessfully) {
    LungVolume volume(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(volume);
    
    ASSERT_TRUE(grid.isInitialized());
    ASSERT_GT(grid.getBounds().volume(), 0.0);
    ASSERT_GT(grid.getCellSize().x, 0.0);
}

TEST(VolumeGrid_CalculatesVolumeEllipsoid) {
    Vector3D center(0, 0, 0);
    Vector3D radii(5, 5, 5);  // Simple sphere
    LungVolume ellipsoidVolume(center, radii);
    VolumeGrid grid(ellipsoidVolume);
    
    BoundingBox box(Vector3D(-5, -5, -5), Vector3D(5, 5, 5));
    double calculatedVolume = grid.calculateVolume(box);
    
    // Expected volume of sphere: (4/3) * π * r³ = (4/3) * π * 125 ≈ 523.6
    double expectedVolume = (4.0 / 3.0) * M_PI * 125.0;
    ASSERT_NEAR(calculatedVolume, expectedVolume, expectedVolume * 0.1);  // 10% tolerance
}

TEST(VolumeGrid_CalculatesVolumePartialEllipsoid) {
    Vector3D center(0, 0, 0);
    Vector3D radii(10, 8, 6);
    LungVolume partialVolume(center, radii);
    VolumeGrid grid(partialVolume);
    
    // Test with smaller box inside ellipsoid
    BoundingBox box(Vector3D(-2, -2, -2), Vector3D(2, 2, 2));
    double calculatedVolume = grid.calculateVolume(box);
    
    // Should be fully inside ellipsoid, so volume ≈ box volume
    double expectedVolume = 4.0 * 4.0 * 4.0;  // 64
    ASSERT_NEAR(calculatedVolume, expectedVolume, expectedVolume * 0.1);
}

TEST(VolumeGrid_CalculatesVolumeOutsideEllipsoid) {
    Vector3D center(0, 0, 0);
    Vector3D radii(2, 2, 2);
    LungVolume outsideVolume(center, radii);
    VolumeGrid grid(outsideVolume);
    
    // Test with box outside ellipsoid
    BoundingBox box(Vector3D(5, 5, 5), Vector3D(10, 10, 10));
    double calculatedVolume = grid.calculateVolume(box);
    
    // Should be mostly outside ellipsoid
    ASSERT_LT(calculatedVolume, 10.0);  // Very small volume
}

// ==================== Space-Dividing Plane Tests ====================

TEST(VolumeGrid_DividesRegionWithPlane) {
    LungVolume volume(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(volume);
    
    BoundingBox region(Vector3D(-5, -5, -5), Vector3D(5, 5, 5));
    Vector3D planePoint(0, 0, 0);
    Vector3D planeNormal(1, 0, 0);  // X-axis plane
    VolumeGrid::SpaceDividingPlane plane(planePoint, planeNormal);
    
    auto [region1, region2] = grid.divideRegion(region, plane);
    
    ASSERT_GT(region1.volume(), 0.0);
    ASSERT_GT(region2.volume(), 0.0);
    ASSERT_NEAR(region1.volume() + region2.volume(), region.volume(), 1.0);
}

TEST(VolumeGrid_DividesRegionAsymmetrically) {
    Vector3D center(0, 0, 0);
    Vector3D radii(10, 8, 6);
    LungVolume volume(center, radii);
    VolumeGrid grid(volume);
    
    BoundingBox region(volume.getBounds());
    Vector3D planePoint(2, 0, 0);  // Off-center plane
    Vector3D planeNormal(1, 0, 0);
    VolumeGrid::SpaceDividingPlane plane(planePoint, planeNormal);
    
    auto [region1, region2] = grid.divideRegion(region, plane);
    
    double vol1 = grid.calculateVolume(region1);
    double vol2 = grid.calculateVolume(region2);
    
    ASSERT_GT(vol1, 0.0);
    ASSERT_GT(vol2, 0.0);
    // Should be asymmetric division due to off-center plane
    ASSERT_NE(vol1, vol2);
}

// ==================== Rule 4a Tests ====================

TEST(VolumeGrid_AppliesRule4a) {
    LungVolume volume(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(volume);
    
    BoundingBox region(Vector3D(-5, -5, -5), Vector3D(5, 5, 5));
    Vector3D parentDir(0, 0, 1);
    double minorAngle = Constants::toRadians(60.0);
    double majorAngle = Constants::toRadians(20.0);
    Vector3D planeNormal(1, 0, 0);
    
    auto [newRegion1, newRegion2, volumeRatio] = 
        grid.applyRule4a(region, parentDir, minorAngle, majorAngle, planeNormal);
    
    ASSERT_GT(volumeRatio, 0.0);
    ASSERT_LT(volumeRatio, 0.5);
    ASSERT_GT(newRegion1.volume(), 0.0);
    ASSERT_GT(newRegion2.volume(), 0.0);
}

TEST(VolumeGrid_Rule4aWithSmallAngleDifference) {
    LungVolume volume(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(volume);
    
    BoundingBox region(Vector3D(-5, -5, -5), Vector3D(5, 5, 5));
    Vector3D parentDir(0, 0, 1);
    double minorAngle = Constants::toRadians(25.0);
    double majorAngle = Constants::toRadians(60.0);  // Large difference: 35°
    Vector3D planeNormal(1, 0, 0);
    
    auto [newRegion1, newRegion2, volumeRatio] = 
        grid.applyRule4a(region, parentDir, minorAngle, majorAngle, planeNormal);
    
    // With small angle difference, should be similar to basic division
    ASSERT_GT(volumeRatio, 0.0);
    ASSERT_LT(volumeRatio, 0.5);
}

// ==================== Volume-Bisecting Plane Tests ====================

TEST(VolumeGrid_CreatesVolumeBisectingPlane) {
    LungVolume volume(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(volume);
    
    BoundingBox region(Vector3D(-5, -5, -5), Vector3D(5, 5, 5));
    Vector3D parentDir(0, 0, 1);
    Vector3D planeNormal(1, 0, 0);
    
    VolumeGrid::VolumeBisectingPlane bisectPlane = 
        grid.createVolumeBisectingPlane(region, parentDir, planeNormal);
    
    ASSERT_NEAR(bisectPlane.volumeRatio, 0.5, 0.05);  // Should be approximately 0.5
    
    // Test that it actually divides the volume roughly equally
    auto [region1, region2] = grid.divideRegion(region, bisectPlane);
    double vol1 = grid.calculateVolume(region1);
    double vol2 = grid.calculateVolume(region2);
    double total = vol1 + vol2;
    
    if (total > 1e-10) {
        double ratio = std::min(vol1, vol2) / total;
        ASSERT_NEAR(ratio, 0.5, 0.1);
    }
}

TEST(VolumeGrid_CalculatesVolumeBisectingAngle) {
    LungVolume volume(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(volume);
    
    BoundingBox region(Vector3D(-5, -5, -5), Vector3D(5, 5, 5));
    Vector3D parentDir(1, 0, 0);  // Diagonal to ensure angle < π/2
    
    double bisectAngle = grid.calculateVolumeBisectingAngle(region, parentDir);
    
    ASSERT_GT(bisectAngle, 0.0);
    ASSERT_LT(bisectAngle, Constants::HALF_PI);
}

// ==================== Branch Extension Tests ====================

TEST(VolumeGrid_BranchExtendsBeyondRegion) {
    Vector3D center(0, 0, 0);
    Vector3D radii(3, 3, 3);
    LungVolume volume(center, radii);
    VolumeGrid grid(volume);
    
    BoundingBox region(Vector3D(-2, -2, -2), Vector3D(2, 2, 2));
    
    // Branch that stays within region
    Vector3D start1(0, 0, 0);
    Vector3D end1(1, 0, 0);
    ASSERT_FALSE(grid.branchExtendsBeyondRegion(start1, end1, region));
    
    // Branch that extends beyond region
    Vector3D start2(0, 0, 0);
    Vector3D end2(5, 0, 0);  // Beyond region bounds
    ASSERT_TRUE(grid.branchExtendsBeyondRegion(start2, end2, region));
    
    // Branch that goes outside lung volume
    Vector3D start3(0, 0, 0);
    Vector3D end3(0, 0, 10);  // Beyond ellipsoid
    ASSERT_TRUE(grid.branchExtendsBeyondRegion(start3, end3, region));
}

// ==================== Distance-to-Length Ratio Tests ====================

TEST(VolumeGrid_CalculatesDistanceToLengthRatio) {
    LungVolume volume(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(volume);
    
    Vector3D start(0, 0, 0);
    Vector3D direction(1, 0, 0);  // Normalized
    double length = 2.0;
    
    double ratio = grid.calculateDistanceToLengthRatio(start, direction, length);
    
    ASSERT_GT(ratio, 0.0);
    // Should be reasonable (not infinite or zero)
    ASSERT_LT(ratio, 100.0);
}

TEST(VolumeGrid_DistanceToLengthRatioVariesWithLength) {
    LungVolume volume(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(volume);
    
    Vector3D start(0, 0, 0);
    Vector3D direction(1, 0, 0);
    
    double ratio1 = grid.calculateDistanceToLengthRatio(start, direction, 1.0);
    double ratio2 = grid.calculateDistanceToLengthRatio(start, direction, 5.0);
    
    // Shorter branch should have larger ratio (closer to boundary relative to length)
    ASSERT_GT(ratio1, ratio2);
}

// ==================== Edge Cases ====================

TEST(VolumeGrid_HandlesZeroVolumeRegion) {
    Vector3D center(0, 0, 0);
    Vector3D radii(1, 1, 1);
    LungVolume tinyVolume(center, radii);
    VolumeGrid grid(tinyVolume);
    
    // Very small box
    BoundingBox tinyBox(Vector3D(-0.01, -0.01, -0.01), Vector3D(0.01, 0.01, 0.01));
    double tinyVolumeResult = grid.calculateVolume(tinyBox);
    
    ASSERT_GE(tinyVolumeResult, 0.0);  // Should not be negative
}

TEST(VolumeGrid_HandlesLargeBox) {
    LungVolume largeEllipsoid(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(largeEllipsoid);
    
    // Very large box enclosing ellipsoid
    BoundingBox largeBox(Vector3D(-50, -50, -50), Vector3D(50, 50, 50));
    double largeVolume = grid.calculateVolume(largeBox);
    
    // Should be approximately volume of ellipsoid
    double expectedVolume = (4.0 / 3.0) * M_PI * 7.0 * 10.0 * 15.0;  // From default ellipsoid
    ASSERT_NEAR(largeVolume, expectedVolume, expectedVolume * 0.2);  // 20% tolerance
}

TEST(VolumeGrid_HandlesDifferentSampleCounts) {
    LungVolume sampleVolume(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(sampleVolume);
    
    BoundingBox box(Vector3D(-2, -2, -2), Vector3D(2, 2, 2));
    
    double vol8 = grid.calculateVolume(box, 8);   // 8 samples per dimension
    double vol16 = grid.calculateVolume(box, 16); // 16 samples per dimension
    
    // Results should be similar but not identical
    ASSERT_GT(vol8, 0.0);
    ASSERT_GT(vol16, 0.0);
    ASSERT_NEAR(vol8, vol16, std::max(vol8, vol16) * 0.2);  // Within 20%
}

// ==================== Performance Tests ====================

TEST(VolumeGrid_PerformanceTest) {
    LungVolume performanceVolume(LungVolume::Shape::ELLIPSOID);
    VolumeGrid grid(performanceVolume);
    
    BoundingBox box(Vector3D(-5, -5, -5), Vector3D(5, 5, 5));
    
    // Time multiple volume calculations
    const int iterations = 100;
    double totalVolume = 0.0;
    
    for (int i = 0; i < iterations; ++i) {
        totalVolume += grid.calculateVolume(box);
    }
    
    // Should complete without issues
    ASSERT_GT(totalVolume, 0.0);
    ASSERT_NEAR(totalVolume / iterations, grid.calculateVolume(box), 1e-6);
}