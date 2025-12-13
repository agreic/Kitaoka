/**
 * @file test_vector3d.cpp
 * @brief Unit tests for Vector3D class
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#include "TestFramework.h"
#include "Vector3D.h"
#include <cmath>

using namespace Kitaoka;

// ==================== Construction Tests ====================

TEST(Vector3D_DefaultConstruction) {
    Vector3D v;
    ASSERT_EQ(0.0, v.x);
    ASSERT_EQ(0.0, v.y);
    ASSERT_EQ(0.0, v.z);
}

TEST(Vector3D_ParameterizedConstruction) {
    Vector3D v(1.0, 2.0, 3.0);
    ASSERT_EQ(1.0, v.x);
    ASSERT_EQ(2.0, v.y);
    ASSERT_EQ(3.0, v.z);
}

TEST(Vector3D_CopyConstruction) {
    Vector3D v1(1.0, 2.0, 3.0);
    Vector3D v2(v1);
    ASSERT_EQ(v1.x, v2.x);
    ASSERT_EQ(v1.y, v2.y);
    ASSERT_EQ(v1.z, v2.z);
}

// ==================== Static Factory Tests ====================

TEST(Vector3D_StaticFactories) {
    Vector3D zero = Vector3D::zero();
    ASSERT_EQ(0.0, zero.x);
    ASSERT_EQ(0.0, zero.y);
    ASSERT_EQ(0.0, zero.z);
    
    Vector3D unitX = Vector3D::unitX();
    ASSERT_EQ(1.0, unitX.x);
    ASSERT_EQ(0.0, unitX.y);
    ASSERT_EQ(0.0, unitX.z);
    
    Vector3D unitY = Vector3D::unitY();
    ASSERT_EQ(0.0, unitY.x);
    ASSERT_EQ(1.0, unitY.y);
    ASSERT_EQ(0.0, unitY.z);
    
    Vector3D unitZ = Vector3D::unitZ();
    ASSERT_EQ(0.0, unitZ.x);
    ASSERT_EQ(0.0, unitZ.y);
    ASSERT_EQ(1.0, unitZ.z);
}

// ==================== Arithmetic Tests ====================

TEST(Vector3D_Addition) {
    Vector3D v1(1.0, 2.0, 3.0);
    Vector3D v2(4.0, 5.0, 6.0);
    Vector3D sum = v1 + v2;
    ASSERT_EQ(5.0, sum.x);
    ASSERT_EQ(7.0, sum.y);
    ASSERT_EQ(9.0, sum.z);
}

TEST(Vector3D_Subtraction) {
    Vector3D v1(4.0, 5.0, 6.0);
    Vector3D v2(1.0, 2.0, 3.0);
    Vector3D diff = v1 - v2;
    ASSERT_EQ(3.0, diff.x);
    ASSERT_EQ(3.0, diff.y);
    ASSERT_EQ(3.0, diff.z);
}

TEST(Vector3D_ScalarMultiplication) {
    Vector3D v(1.0, 2.0, 3.0);
    Vector3D scaled = v * 2.0;
    ASSERT_EQ(2.0, scaled.x);
    ASSERT_EQ(4.0, scaled.y);
    ASSERT_EQ(6.0, scaled.z);
    
    // Test commutative scalar multiplication
    Vector3D scaled2 = 2.0 * v;
    ASSERT_EQ(scaled.x, scaled2.x);
    ASSERT_EQ(scaled.y, scaled2.y);
    ASSERT_EQ(scaled.z, scaled2.z);
}

TEST(Vector3D_ScalarDivision) {
    Vector3D v(2.0, 4.0, 6.0);
    Vector3D divided = v / 2.0;
    ASSERT_EQ(1.0, divided.x);
    ASSERT_EQ(2.0, divided.y);
    ASSERT_EQ(3.0, divided.z);
}

TEST(Vector3D_Negation) {
    Vector3D v(1.0, -2.0, 3.0);
    Vector3D neg = -v;
    ASSERT_EQ(-1.0, neg.x);
    ASSERT_EQ(2.0, neg.y);
    ASSERT_EQ(-3.0, neg.z);
}

// ==================== Vector Operations Tests ====================

TEST(Vector3D_DotProduct) {
    Vector3D v1(1.0, 2.0, 3.0);
    Vector3D v2(4.0, 5.0, 6.0);
    double dot = v1.dot(v2);
    ASSERT_EQ(32.0, dot);  // 1*4 + 2*5 + 3*6 = 4 + 10 + 18 = 32
}

TEST(Vector3D_DotProductOrthogonal) {
    Vector3D v1 = Vector3D::unitX();
    Vector3D v2 = Vector3D::unitY();
    ASSERT_EQ(0.0, v1.dot(v2));
}

TEST(Vector3D_CrossProduct) {
    Vector3D v1 = Vector3D::unitX();
    Vector3D v2 = Vector3D::unitY();
    Vector3D cross = v1.cross(v2);
    ASSERT_EQ(0.0, cross.x);
    ASSERT_EQ(0.0, cross.y);
    ASSERT_EQ(1.0, cross.z);
}

TEST(Vector3D_CrossProductAnticommutative) {
    Vector3D v1(1.0, 2.0, 3.0);
    Vector3D v2(4.0, 5.0, 6.0);
    Vector3D cross1 = v1.cross(v2);
    Vector3D cross2 = v2.cross(v1);
    ASSERT_EQ(-cross1.x, cross2.x);
    ASSERT_EQ(-cross1.y, cross2.y);
    ASSERT_EQ(-cross1.z, cross2.z);
}

TEST(Vector3D_Length) {
    Vector3D v(3.0, 4.0, 0.0);
    ASSERT_EQ(5.0, v.length());
    
    Vector3D v2(1.0, 1.0, 1.0);
    ASSERT_NEAR(std::sqrt(3.0), v2.length(), 1e-10);
}

TEST(Vector3D_LengthSquared) {
    Vector3D v(3.0, 4.0, 0.0);
    ASSERT_EQ(25.0, v.lengthSquared());
}

TEST(Vector3D_Normalization) {
    Vector3D v(3.0, 4.0, 0.0);
    Vector3D n = v.normalized();
    ASSERT_NEAR(1.0, n.length(), 1e-10);
    ASSERT_NEAR(0.6, n.x, 1e-10);
    ASSERT_NEAR(0.8, n.y, 1e-10);
    ASSERT_NEAR(0.0, n.z, 1e-10);
}

TEST(Vector3D_NormalizeInPlace) {
    Vector3D v(3.0, 4.0, 0.0);
    v.normalize();
    ASSERT_NEAR(1.0, v.length(), 1e-10);
}

TEST(Vector3D_Distance) {
    Vector3D v1(0.0, 0.0, 0.0);
    Vector3D v2(3.0, 4.0, 0.0);
    ASSERT_EQ(5.0, v1.distance(v2));
    ASSERT_EQ(5.0, v2.distance(v1));
}

TEST(Vector3D_AngleTo) {
    Vector3D v1 = Vector3D::unitX();
    Vector3D v2 = Vector3D::unitY();
    ASSERT_NEAR(M_PI / 2.0, v1.angleTo(v2), 1e-10);
    
    Vector3D v3 = Vector3D::unitX();
    ASSERT_NEAR(0.0, v1.angleTo(v3), 1e-10);
    
    Vector3D v4 = -Vector3D::unitX();
    ASSERT_NEAR(M_PI, v1.angleTo(v4), 1e-10);
}

// ==================== Interpolation Tests ====================

TEST(Vector3D_Lerp) {
    Vector3D v1(0.0, 0.0, 0.0);
    Vector3D v2(10.0, 20.0, 30.0);
    
    Vector3D mid = v1.lerp(v2, 0.5);
    ASSERT_EQ(5.0, mid.x);
    ASSERT_EQ(10.0, mid.y);
    ASSERT_EQ(15.0, mid.z);
    
    Vector3D start = v1.lerp(v2, 0.0);
    ASSERT_EQ(v1.x, start.x);
    ASSERT_EQ(v1.y, start.y);
    ASSERT_EQ(v1.z, start.z);
    
    Vector3D end = v1.lerp(v2, 1.0);
    ASSERT_EQ(v2.x, end.x);
    ASSERT_EQ(v2.y, end.y);
    ASSERT_EQ(v2.z, end.z);
}

// ==================== Comparison Tests ====================

TEST(Vector3D_Equality) {
    Vector3D v1(1.0, 2.0, 3.0);
    Vector3D v2(1.0, 2.0, 3.0);
    Vector3D v3(1.0, 2.0, 4.0);
    
    ASSERT_TRUE(v1 == v2);
    ASSERT_FALSE(v1 == v3);
}

TEST(Vector3D_ApproxEquals) {
    Vector3D v1(1.0, 2.0, 3.0);
    Vector3D v2(1.0000001, 2.0, 3.0);
    
    ASSERT_TRUE(v1.approxEquals(v2, 1e-6));
    ASSERT_FALSE(v1.approxEquals(v2, 1e-8));
}

// ==================== Array Access Tests ====================

TEST(Vector3D_ArrayAccess) {
    Vector3D v(1.0, 2.0, 3.0);
    ASSERT_EQ(1.0, v[0]);
    ASSERT_EQ(2.0, v[1]);
    ASSERT_EQ(3.0, v[2]);
    
    v[0] = 10.0;
    ASSERT_EQ(10.0, v.x);
}

// ==================== Exception Tests ====================

TEST(Vector3D_DivisionByZeroThrows) {
    Vector3D v(1.0, 2.0, 3.0);
    ASSERT_THROWS(v / 0.0, std::runtime_error);
}

TEST(Vector3D_NormalizeZeroVectorThrows) {
    Vector3D v(0.0, 0.0, 0.0);
    ASSERT_THROWS((void)v.normalized(), std::runtime_error);
}
