/**
 * @file test_lung_volume.cpp
 * @brief Unit tests for LungVolume class
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#include "TestFramework.h"
#include "LungVolume.h"
#include <cmath>

using namespace Kitaoka;

// ==================== Construction Tests ====================

TEST(LungVolume_DefaultConstruction) {
    LungVolume volume;
    
    ASSERT_EQ(LungVolume::Shape::ELLIPSOID, volume.getShape());
    ASSERT_GT(volume.getVolume(), 0.0);
}

TEST(LungVolume_ShapeConstruction) {
    LungVolume ellipsoid(LungVolume::Shape::ELLIPSOID);
    ASSERT_EQ(LungVolume::Shape::ELLIPSOID, ellipsoid.getShape());
    
    LungVolume leftLung(LungVolume::Shape::LEFT_LUNG);
    ASSERT_EQ(LungVolume::Shape::LEFT_LUNG, leftLung.getShape());
    
    LungVolume rightLung(LungVolume::Shape::RIGHT_LUNG);
    ASSERT_EQ(LungVolume::Shape::RIGHT_LUNG, rightLung.getShape());
}

TEST(LungVolume_EllipsoidConstruction) {
    Vector3D center(0, 0, 0);
    Vector3D radii(5, 10, 15);
    
    LungVolume volume(center, radii);
    
    ASSERT_EQ(LungVolume::Shape::ELLIPSOID, volume.getShape());
    ASSERT_TRUE(center.approxEquals(volume.getCenter(), 1e-10));
    ASSERT_TRUE(radii.approxEquals(volume.getRadii(), 1e-10));
}

// ==================== Volume Tests ====================

TEST(LungVolume_EllipsoidVolume) {
    Vector3D center(0, 0, 0);
    Vector3D radii(1, 1, 1);  // Unit sphere
    
    LungVolume volume(center, radii);
    
    // Volume of unit sphere = (4/3)π
    ASSERT_NEAR((4.0/3.0) * M_PI, volume.getVolume(), 1e-10);
}

TEST(LungVolume_EllipsoidVolumeGeneral) {
    Vector3D center(0, 0, 0);
    Vector3D radii(2, 3, 4);
    
    LungVolume volume(center, radii);
    
    // Volume = (4/3)π * a * b * c
    double expected = (4.0/3.0) * M_PI * 2.0 * 3.0 * 4.0;
    ASSERT_NEAR(expected, volume.getVolume(), 1e-10);
}

// ==================== Containment Tests ====================

TEST(LungVolume_ContainsCenter) {
    Vector3D center(5, 5, 5);
    Vector3D radii(10, 10, 10);
    
    LungVolume volume(center, radii);
    
    ASSERT_TRUE(volume.contains(center));
}

TEST(LungVolume_ContainsInsidePoint) {
    Vector3D center(0, 0, 0);
    Vector3D radii(10, 10, 10);
    
    LungVolume volume(center, radii);
    
    ASSERT_TRUE(volume.contains(Vector3D(1, 1, 1)));
    ASSERT_TRUE(volume.contains(Vector3D(5, 0, 0)));
    ASSERT_TRUE(volume.contains(Vector3D(0, 5, 0)));
    ASSERT_TRUE(volume.contains(Vector3D(0, 0, 5)));
}

TEST(LungVolume_DoesNotContainOutsidePoint) {
    Vector3D center(0, 0, 0);
    Vector3D radii(10, 10, 10);
    
    LungVolume volume(center, radii);
    
    ASSERT_FALSE(volume.contains(Vector3D(15, 0, 0)));
    ASSERT_FALSE(volume.contains(Vector3D(0, 15, 0)));
    ASSERT_FALSE(volume.contains(Vector3D(0, 0, 15)));
}

TEST(LungVolume_ContainsOnSurface) {
    Vector3D center(0, 0, 0);
    Vector3D radii(10, 10, 10);
    
    LungVolume volume(center, radii);
    
    // Points exactly on surface should be approximately at SDF = 0
    Vector3D surfacePoint(10, 0, 0);
    ASSERT_NEAR(0.0, std::abs(volume.signedDistance(surfacePoint)), 1.0);
}

// ==================== Signed Distance Tests ====================

TEST(LungVolume_SDFNegativeInside) {
    Vector3D center(0, 0, 0);
    Vector3D radii(10, 10, 10);
    
    LungVolume volume(center, radii);
    
    ASSERT_LT(volume.signedDistance(center), 0.0);
    ASSERT_LT(volume.signedDistance(Vector3D(1, 0, 0)), 0.0);
}

TEST(LungVolume_SDFPositiveOutside) {
    Vector3D center(0, 0, 0);
    Vector3D radii(10, 10, 10);
    
    LungVolume volume(center, radii);
    
    ASSERT_GT(volume.signedDistance(Vector3D(20, 0, 0)), 0.0);
    ASSERT_GT(volume.signedDistance(Vector3D(0, 20, 0)), 0.0);
}

TEST(LungVolume_DistanceToSurface) {
    Vector3D center(0, 0, 0);
    Vector3D radii(10, 10, 10);
    
    LungVolume volume(center, radii);
    
    // Distance from center should be approximately radius
    double dist = volume.distanceToSurface(center);
    ASSERT_GT(dist, 0.0);
}

// ==================== Surface Normal Tests ====================

TEST(LungVolume_SurfaceNormalPointsOutward) {
    Vector3D center(0, 0, 0);
    Vector3D radii(10, 10, 10);
    
    LungVolume volume(center, radii);
    
    // Normal at +X surface should point in +X direction
    Vector3D normal = volume.surfaceNormal(Vector3D(10, 0, 0));
    ASSERT_GT(normal.x, 0.5);  // Should be mostly in +X
}

TEST(LungVolume_SurfaceNormalIsNormalized) {
    Vector3D center(0, 0, 0);
    Vector3D radii(10, 10, 10);
    
    LungVolume volume(center, radii);
    
    Vector3D normal = volume.surfaceNormal(Vector3D(10, 0, 0));
    ASSERT_NEAR(1.0, normal.length(), 1e-6);
}

// ==================== Bounding Box Tests ====================

TEST(LungVolume_BoundsContainVolume) {
    Vector3D center(5, 5, 5);
    Vector3D radii(3, 4, 5);
    
    LungVolume volume(center, radii);
    const BoundingBox& bounds = volume.getBounds();
    
    // Bounds should contain center ± radii
    ASSERT_LE(bounds.min().x, center.x - radii.x);
    ASSERT_GE(bounds.max().x, center.x + radii.x);
    ASSERT_LE(bounds.min().y, center.y - radii.y);
    ASSERT_GE(bounds.max().y, center.y + radii.y);
    ASSERT_LE(bounds.min().z, center.z - radii.z);
    ASSERT_GE(bounds.max().z, center.z + radii.z);
}

// ==================== Volume Subdivision Tests ====================

TEST(LungVolume_SubdivideReturnsTwo) {
    LungVolume volume(Vector3D(0, 0, 0), Vector3D(10, 10, 10));
    
    auto [box1, box2] = volume.subdivideVolume(volume.getBounds(), Vector3D(1, 0, 0));
    
    ASSERT_TRUE(box1.isInitialized());
    ASSERT_TRUE(box2.isInitialized());
}

TEST(LungVolume_SubdividedVolumesSmaller) {
    LungVolume volume(Vector3D(0, 0, 0), Vector3D(10, 10, 10));
    BoundingBox original = volume.getBounds();
    
    auto [box1, box2] = volume.subdivideVolume(original, Vector3D(1, 0, 0));
    
    ASSERT_LT(box1.volume(), original.volume());
    ASSERT_LT(box2.volume(), original.volume());
}

// ==================== Different Shape Tests ====================

TEST(LungVolume_LeftLungShape) {
    LungVolume volume(LungVolume::Shape::LEFT_LUNG);
    
    // Left lung should be positioned to the left (negative X)
    ASSERT_LT(volume.getCenter().x, 0.0);
}

TEST(LungVolume_RightLungShape) {
    LungVolume volume(LungVolume::Shape::RIGHT_LUNG);
    
    // Right lung should be positioned to the right (positive X)
    ASSERT_GT(volume.getCenter().x, 0.0);
}

TEST(LungVolume_FullLungsShape) {
    LungVolume volume(LungVolume::Shape::FULL_LUNGS);
    
    // Full lungs centered at origin (approximately)
    ASSERT_NEAR(0.0, volume.getCenter().x, 1.0);
}

TEST(LungVolume_FullLungsContainsBothSides) {
    LungVolume volume(LungVolume::Shape::FULL_LUNGS);
    
    // Should contain points in both left and right halves
    ASSERT_TRUE(volume.contains(Vector3D(-4, 0, 5)));
    ASSERT_TRUE(volume.contains(Vector3D(4, 0, 5)));
}

// ==================== Computational Shape Tests ====================

TEST(LungVolume_ComputationalLeftConstruction) {
    LungVolume volume(LungVolume::Shape::COMPUTATIONAL_LEFT);
    
    ASSERT_EQ(LungVolume::Shape::COMPUTATIONAL_LEFT, volume.getShape());
    ASSERT_LT(volume.getCenter().x, 0.0);  // Left lung positioned left
    ASSERT_NEAR(1180.0, volume.getVolume(), 50.0);  // Expected volume
}

TEST(LungVolume_ComputationalRightConstruction) {
    LungVolume volume(LungVolume::Shape::COMPUTATIONAL_RIGHT);
    
    ASSERT_EQ(LungVolume::Shape::COMPUTATIONAL_RIGHT, volume.getShape());
    ASSERT_GT(volume.getCenter().x, 0.0);  // Right lung positioned right
    ASSERT_NEAR(1420.0, volume.getVolume(), 50.0);  // Expected volume
}

TEST(LungVolume_ComputationalFullConstruction) {
    LungVolume volume(LungVolume::Shape::COMPUTATIONAL_FULL);
    
    ASSERT_EQ(LungVolume::Shape::COMPUTATIONAL_FULL, volume.getShape());
    ASSERT_NEAR(0.0, volume.getCenter().x, 1.0);  // Centered at origin
    ASSERT_NEAR(2600.0, volume.getVolume(), 100.0);  // Expected volume
}

TEST(LungVolume_ComputationalLeftContainsMainBody) {
    LungVolume volume(LungVolume::Shape::COMPUTATIONAL_LEFT);
    
    // Should contain main body points
    ASSERT_TRUE(volume.contains(Vector3D(-5, 0, 3)));
    ASSERT_TRUE(volume.contains(Vector3D(-3, 0, 3)));
    ASSERT_TRUE(volume.contains(Vector3D(-7, 0, 3)));
}

TEST(LungVolume_ComputationalRightContainsMainBody) {
    LungVolume volume(LungVolume::Shape::COMPUTATIONAL_RIGHT);
    
    // Should contain main body points
    ASSERT_TRUE(volume.contains(Vector3D(5, 0, 3)));
    ASSERT_TRUE(volume.contains(Vector3D(3, 0, 3)));
    ASSERT_TRUE(volume.contains(Vector3D(7, 0, 3)));
}

TEST(LungVolume_ComputationalLeftCardiacNotch) {
    LungVolume volume(LungVolume::Shape::COMPUTATIONAL_LEFT);
    
    // Should have cardiac notch - point near medial side should be outside
    ASSERT_FALSE(volume.contains(Vector3D(-1, 0, 2)));  // Near where heart would be
}

TEST(LungVolume_ComputationalRightLobes) {
    LungVolume volume(LungVolume::Shape::COMPUTATIONAL_RIGHT);
    
    // Should contain distinct lobe regions
    ASSERT_TRUE(volume.contains(Vector3D(7, 0, 9)));   // Superior lobe
    ASSERT_TRUE(volume.contains(Vector3D(8, 3, 4)));   // Middle lobe
    ASSERT_TRUE(volume.contains(Vector3D(4, 0, -2)));  // Inferior lobe
}

TEST(LungVolume_ComputationalFullContainsBothSides) {
    LungVolume volume(LungVolume::Shape::COMPUTATIONAL_FULL);
    
    // The computational full lungs have center at (0, 0, 3)
    // Should contain points near the center and in each lung region
    ASSERT_TRUE(volume.contains(Vector3D(0, 0, 3)));    // Center of both lungs
    ASSERT_TRUE(volume.contains(Vector3D(-3, 0, 3)));  // Left lung region  
    ASSERT_TRUE(volume.contains(Vector3D(3, 0, 3)));   // Right lung region
}

TEST(LungVolume_ComputationalSDFReturnsCorrectValues) {
    LungVolume leftLung(LungVolume::Shape::COMPUTATIONAL_LEFT);
    LungVolume rightLung(LungVolume::Shape::COMPUTATIONAL_RIGHT);
    
    // Points inside should have negative SDF
    ASSERT_LT(leftLung.signedDistance(Vector3D(-5, 0, 3)), 0.0);
    ASSERT_LT(rightLung.signedDistance(Vector3D(5, 0, 3)), 0.0);
    
    // Points far outside should have positive SDF
    ASSERT_GT(leftLung.signedDistance(Vector3D(-20, 0, 0)), 0.0);
    ASSERT_GT(rightLung.signedDistance(Vector3D(20, 0, 0)), 0.0);
}

// ==================== Primitive SDF Tests ====================

TEST(LungVolume_SphereSDF) {
    Vector3D center(0, 0, 0);
    double radius = 5.0;
    
    double sdf = LungVolume::sphereSDF(Vector3D(0, 0, 0), center, radius);
    ASSERT_NEAR(-radius, sdf, 1e-10);  // At center
    
    sdf = LungVolume::sphereSDF(Vector3D(5, 0, 0), center, radius);
    ASSERT_NEAR(0.0, sdf, 1e-10);  // On surface
    
    sdf = LungVolume::sphereSDF(Vector3D(10, 0, 0), center, radius);
    ASSERT_NEAR(5.0, sdf, 1e-10);  // Outside
}

TEST(LungVolume_BoxSDF) {
    Vector3D center(0, 0, 0);
    Vector3D size(1, 1, 1);  // 2x2x2 box (half-extents of 1, so box goes from -1 to 1)
    
    double sdf = LungVolume::boxSDF(Vector3D(0, 0, 0), center, size);
    ASSERT_LT(sdf, 0.0);  // Inside
    
    sdf = LungVolume::boxSDF(Vector3D(1, 0, 0), center, size);
    ASSERT_NEAR(0.0, sdf, 1e-10);  // On surface (x = size.x)
    
    sdf = LungVolume::boxSDF(Vector3D(2, 0, 0), center, size);
    ASSERT_GT(sdf, 0.0);  // Outside
}

TEST(LungVolume_CylinderSDF) {
    Vector3D center(0, 0, 0);
    double radius = 3.0;
    double height = 6.0;
    
    double sdf = LungVolume::cylinderSDF(Vector3D(0, 0, 0), center, radius, height);
    ASSERT_LT(sdf, 0.0);  // Inside
    
    sdf = LungVolume::cylinderSDF(Vector3D(3, 0, 0), center, radius, height);
    ASSERT_NEAR(0.0, sdf, 1e-10);  // On side surface
    
    sdf = LungVolume::cylinderSDF(Vector3D(0, 0, 3), center, radius, height);
    ASSERT_NEAR(0.0, sdf, 1e-10);  // On top surface
}

// ==================== SDF Operation Tests ====================

TEST(LungVolume_SDFUnion) {
    double a = -2.0;  // Inside shape A
    double b = -1.0;  // Inside shape B
    
    double result = LungVolume::sdfUnion(a, b);
    ASSERT_NEAR(-2.0, result, 1e-10);  // Should return min
    
    result = LungVolume::sdfUnion(-1.0, 2.0);  // One inside, one outside
    ASSERT_NEAR(-1.0, result, 1e-10);
}

TEST(LungVolume_SDFIntersection) {
    double a = -2.0;  // Inside shape A
    double b = -1.0;  // Inside shape B
    
    double result = LungVolume::sdfIntersection(a, b);
    ASSERT_NEAR(-1.0, result, 1e-10);  // Should return max
    
    result = LungVolume::sdfIntersection(-1.0, 2.0);  // One inside, one outside
    ASSERT_NEAR(2.0, result, 1e-10);
}

TEST(LungVolume_SDFDifference) {
    double a = -2.0;  // Main shape (inside)
    double b = -1.0;  // Shape to subtract (also inside)
    
    double result = LungVolume::sdfDifference(a, b);
    ASSERT_NEAR(1.0, result, 1e-10);  // Should return max(a, -b) = max(-2, 1) = 1
    
    result = LungVolume::sdfDifference(-1.0, 2.0);  // Subtract outside shape  
    ASSERT_NEAR(-1.0, result, 1e-10);  // max(-1, -2) = -1
}
