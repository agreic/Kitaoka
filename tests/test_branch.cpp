/**
 * @file test_branch.cpp
 * @brief Unit tests for Branch class
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#include "TestFramework.h"
#include "Branch.h"
#include <cmath>

using namespace Kitaoka;

// ==================== Construction Tests ====================

TEST(Branch_DefaultConstruction) {
    Branch::resetIdCounter();
    Branch b;
    
    ASSERT_EQ(0, b.generation);
    ASSERT_TRUE(b.isTerminal);
    ASSERT_EQ(0.0, b.diameter);
    ASSERT_FALSE(b.hasChildren());
}

TEST(Branch_ParameterizedConstruction) {
    Branch::resetIdCounter();
    Vector3D proximal(0, 0, 0);
    Vector3D distal(0, 0, 10);
    
    Branch b(proximal, distal, 1.0, 5);
    
    ASSERT_EQ(5, b.generation);
    ASSERT_EQ(1.0, b.diameter);
    ASSERT_TRUE(b.isTerminal);
}

TEST(Branch_UniqueIds) {
    Branch::resetIdCounter();
    Branch b1, b2, b3;
    
    ASSERT_NE(b1.id, b2.id);
    ASSERT_NE(b2.id, b3.id);
    ASSERT_NE(b1.id, b3.id);
}

// ==================== Geometry Tests ====================

TEST(Branch_Length) {
    Vector3D proximal(0, 0, 0);
    Vector3D distal(0, 0, 10);
    
    Branch b(proximal, distal, 1.0);
    
    ASSERT_NEAR(10.0, b.length(), 1e-10);
}

TEST(Branch_Direction) {
    Vector3D proximal(0, 0, 0);
    Vector3D distal(0, 0, 10);
    
    Branch b(proximal, distal, 1.0);
    Vector3D dir = b.direction();
    
    ASSERT_NEAR(0.0, dir.x, 1e-10);
    ASSERT_NEAR(0.0, dir.y, 1e-10);
    ASSERT_NEAR(1.0, dir.z, 1e-10);
}

TEST(Branch_DirectionNormalized) {
    Vector3D proximal(0, 0, 0);
    Vector3D distal(3, 4, 0);
    
    Branch b(proximal, distal, 1.0);
    Vector3D dir = b.direction();
    
    ASSERT_NEAR(1.0, dir.length(), 1e-10);
}

TEST(Branch_Midpoint) {
    Vector3D proximal(0, 0, 0);
    Vector3D distal(0, 0, 10);
    
    Branch b(proximal, distal, 1.0);
    Vector3D mid = b.midpoint();
    
    ASSERT_NEAR(0.0, mid.x, 1e-10);
    ASSERT_NEAR(0.0, mid.y, 1e-10);
    ASSERT_NEAR(5.0, mid.z, 1e-10);
}

// ==================== Volume/Area Tests ====================

TEST(Branch_Volume) {
    Vector3D proximal(0, 0, 0);
    Vector3D distal(0, 0, 10);
    double diameter = 2.0;
    
    Branch b(proximal, distal, diameter);
    
    // Volume = π * r² * L = π * 1² * 10 = 10π
    ASSERT_NEAR(M_PI * 10.0, b.volume(), 1e-10);
}

TEST(Branch_SurfaceArea) {
    Vector3D proximal(0, 0, 0);
    Vector3D distal(0, 0, 10);
    double diameter = 2.0;
    
    Branch b(proximal, distal, diameter);
    
    // Lateral surface area = π * d * L = π * 2 * 10 = 20π
    ASSERT_NEAR(M_PI * 20.0, b.surfaceArea(), 1e-10);
}

TEST(Branch_CrossSectionalArea) {
    double diameter = 2.0;
    Branch b(Vector3D::zero(), Vector3D::unitZ(), diameter);
    
    // Area = π * r² = π * 1² = π
    ASSERT_NEAR(M_PI, b.crossSectionalArea(), 1e-10);
}

// ==================== Resistance Tests ====================

TEST(Branch_Resistance) {
    Vector3D proximal(0, 0, 0);
    Vector3D distal(0, 0, 10);
    double diameter = 2.0;
    
    Branch b(proximal, distal, diameter);
    
    // Resistance ∝ L/r⁴ = 10/1⁴ = 10
    ASSERT_NEAR(10.0, b.resistance(), 1e-10);
}

TEST(Branch_ResistanceScalesWithDiameter) {
    Vector3D proximal(0, 0, 0);
    Vector3D distal(0, 0, 10);
    
    Branch b1(proximal, distal, 2.0);  // r = 1
    Branch b2(proximal, distal, 4.0);  // r = 2
    
    // Resistance scales as 1/r⁴, so halving r gives 16x resistance
    // b2 has twice the radius, so 1/16 the resistance
    ASSERT_NEAR(b1.resistance() / 16.0, b2.resistance(), 1e-10);
}

// ==================== Tree Structure Tests ====================

TEST(Branch_HasChildren) {
    auto parent = std::make_shared<Branch>(Vector3D::zero(), Vector3D::unitZ(), 1.0);
    auto child = std::make_shared<Branch>(Vector3D::unitZ(), Vector3D::unitZ() * 2, 0.5);
    
    ASSERT_FALSE(parent->hasChildren());
    
    parent->majorChild = child;
    ASSERT_TRUE(parent->hasChildren());
}

TEST(Branch_CountDescendants) {
    auto root = std::make_shared<Branch>(Vector3D::zero(), Vector3D::unitZ(), 1.0);
    auto child1 = std::make_shared<Branch>(Vector3D::unitZ(), Vector3D::unitZ() * 2, 0.5);
    auto child2 = std::make_shared<Branch>(Vector3D::unitZ(), Vector3D::unitZ() * 2, 0.5);
    auto grandchild = std::make_shared<Branch>(Vector3D::unitZ() * 2, Vector3D::unitZ() * 3, 0.25);
    
    root->majorChild = child1;
    root->minorChild = child2;
    child1->majorChild = grandchild;
    
    ASSERT_EQ(3u, root->countDescendants());
    ASSERT_EQ(1u, child1->countDescendants());
    ASSERT_EQ(0u, child2->countDescendants());
}

// ==================== Bounding Box Tests ====================

TEST(Branch_BoundingBox) {
    Vector3D proximal(0, 0, 0);
    Vector3D distal(10, 0, 0);
    double diameter = 2.0;
    
    Branch b(proximal, distal, diameter);
    BoundingBox bb = b.getBoundingBox();
    
    ASSERT_NEAR(-1.0, bb.min().y, 1e-10);  // Padded by radius
    ASSERT_NEAR(1.0, bb.max().y, 1e-10);
    ASSERT_NEAR(-1.0, bb.min().z, 1e-10);
    ASSERT_NEAR(1.0, bb.max().z, 1e-10);
}

TEST(Branch_SubtreeBoundingBox) {
    auto root = std::make_shared<Branch>(
        Vector3D(0, 0, 0), Vector3D(0, 0, 10), 1.0);
    auto child = std::make_shared<Branch>(
        Vector3D(0, 0, 10), Vector3D(10, 0, 10), 0.5);
    
    root->majorChild = child;
    
    BoundingBox bb = root->getSubtreeBoundingBox();
    
    // Should include both branches
    ASSERT_LE(bb.min().x, -0.5);  // Root padded
    ASSERT_GE(bb.max().x, 10.0);   // Child extends to x=10
    ASSERT_GE(bb.max().z, 10.0);   // Child at z=10
}
