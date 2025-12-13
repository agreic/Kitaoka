/**
 * @file test_matrix3x3.cpp
 * @brief Unit tests for Matrix3x3 class
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#include "TestFramework.h"
#include "Matrix3x3.h"
#include "Vector3D.h"
#include <cmath>

using namespace Kitaoka;

// ==================== Construction Tests ====================

TEST(Matrix3x3_DefaultConstruction_IsIdentity) {
    Matrix3x3 m;
    ASSERT_EQ(1.0, m(0, 0));
    ASSERT_EQ(0.0, m(0, 1));
    ASSERT_EQ(0.0, m(0, 2));
    ASSERT_EQ(0.0, m(1, 0));
    ASSERT_EQ(1.0, m(1, 1));
    ASSERT_EQ(0.0, m(1, 2));
    ASSERT_EQ(0.0, m(2, 0));
    ASSERT_EQ(0.0, m(2, 1));
    ASSERT_EQ(1.0, m(2, 2));
}

TEST(Matrix3x3_ParameterizedConstruction) {
    Matrix3x3 m(1, 2, 3, 4, 5, 6, 7, 8, 9);
    ASSERT_EQ(1.0, m(0, 0));
    ASSERT_EQ(2.0, m(0, 1));
    ASSERT_EQ(3.0, m(0, 2));
    ASSERT_EQ(4.0, m(1, 0));
    ASSERT_EQ(5.0, m(1, 1));
    ASSERT_EQ(6.0, m(1, 2));
    ASSERT_EQ(7.0, m(2, 0));
    ASSERT_EQ(8.0, m(2, 1));
    ASSERT_EQ(9.0, m(2, 2));
}

// ==================== Identity Matrix Tests ====================

TEST(Matrix3x3_IdentityMultiplication) {
    Matrix3x3 identity = Matrix3x3::identity();
    Vector3D v(1.0, 2.0, 3.0);
    Vector3D result = identity * v;
    
    ASSERT_EQ(v.x, result.x);
    ASSERT_EQ(v.y, result.y);
    ASSERT_EQ(v.z, result.z);
}

// ==================== Matrix-Vector Multiplication ====================

TEST(Matrix3x3_VectorMultiplication) {
    Matrix3x3 m(1, 2, 3, 4, 5, 6, 7, 8, 9);
    Vector3D v(1, 0, 0);
    Vector3D result = m * v;
    
    ASSERT_EQ(1.0, result.x);
    ASSERT_EQ(4.0, result.y);
    ASSERT_EQ(7.0, result.z);
}

// ==================== Matrix-Matrix Multiplication ====================

TEST(Matrix3x3_MatrixMultiplication) {
    Matrix3x3 m1(1, 0, 0, 0, 1, 0, 0, 0, 1);
    Matrix3x3 m2(2, 0, 0, 0, 2, 0, 0, 0, 2);
    Matrix3x3 result = m1 * m2;
    
    ASSERT_EQ(2.0, result(0, 0));
    ASSERT_EQ(2.0, result(1, 1));
    ASSERT_EQ(2.0, result(2, 2));
}

// ==================== Transpose Tests ====================

TEST(Matrix3x3_Transpose) {
    Matrix3x3 m(1, 2, 3, 4, 5, 6, 7, 8, 9);
    Matrix3x3 t = m.transpose();
    
    ASSERT_EQ(1.0, t(0, 0));
    ASSERT_EQ(4.0, t(0, 1));
    ASSERT_EQ(7.0, t(0, 2));
    ASSERT_EQ(2.0, t(1, 0));
    ASSERT_EQ(5.0, t(1, 1));
    ASSERT_EQ(8.0, t(1, 2));
    ASSERT_EQ(3.0, t(2, 0));
    ASSERT_EQ(6.0, t(2, 1));
    ASSERT_EQ(9.0, t(2, 2));
}

// ==================== Determinant Tests ====================

TEST(Matrix3x3_Determinant_Identity) {
    Matrix3x3 identity = Matrix3x3::identity();
    ASSERT_EQ(1.0, identity.determinant());
}

TEST(Matrix3x3_Determinant_Singular) {
    // All rows same = singular matrix
    Matrix3x3 m(1, 2, 3, 1, 2, 3, 1, 2, 3);
    ASSERT_EQ(0.0, m.determinant());
}

TEST(Matrix3x3_Determinant_General) {
    Matrix3x3 m(1, 2, 3, 4, 5, 6, 7, 8, 10);
    // det = 1*(5*10-6*8) - 2*(4*10-6*7) + 3*(4*8-5*7)
    //     = 1*(50-48) - 2*(40-42) + 3*(32-35)
    //     = 2 + 4 - 9 = -3
    ASSERT_NEAR(-3.0, m.determinant(), 1e-10);
}

// ==================== Rotation Tests ====================

TEST(Matrix3x3_RotationX) {
    double angle = M_PI / 2.0;  // 90 degrees
    Matrix3x3 rot = Matrix3x3::rotationX(angle);
    
    // Rotating Y axis should give Z axis
    Vector3D v = Vector3D::unitY();
    Vector3D result = rot * v;
    
    ASSERT_NEAR(0.0, result.x, 1e-10);
    ASSERT_NEAR(0.0, result.y, 1e-10);
    ASSERT_NEAR(1.0, result.z, 1e-10);
}

TEST(Matrix3x3_RotationY) {
    double angle = M_PI / 2.0;  // 90 degrees
    Matrix3x3 rot = Matrix3x3::rotationY(angle);
    
    // Rotating Z axis should give X axis
    Vector3D v = Vector3D::unitZ();
    Vector3D result = rot * v;
    
    ASSERT_NEAR(1.0, result.x, 1e-10);
    ASSERT_NEAR(0.0, result.y, 1e-10);
    ASSERT_NEAR(0.0, result.z, 1e-10);
}

TEST(Matrix3x3_RotationZ) {
    double angle = M_PI / 2.0;  // 90 degrees
    Matrix3x3 rot = Matrix3x3::rotationZ(angle);
    
    // Rotating X axis should give Y axis
    Vector3D v = Vector3D::unitX();
    Vector3D result = rot * v;
    
    ASSERT_NEAR(0.0, result.x, 1e-10);
    ASSERT_NEAR(1.0, result.y, 1e-10);
    ASSERT_NEAR(0.0, result.z, 1e-10);
}

TEST(Matrix3x3_RotationAroundAxis) {
    // Rotate around Z axis by 90 degrees
    Vector3D axis = Vector3D::unitZ();
    double angle = M_PI / 2.0;
    Matrix3x3 rot = Matrix3x3::rotationAxis(axis, angle);
    
    Vector3D v = Vector3D::unitX();
    Vector3D result = rot * v;
    
    ASSERT_NEAR(0.0, result.x, 1e-10);
    ASSERT_NEAR(1.0, result.y, 1e-10);
    ASSERT_NEAR(0.0, result.z, 1e-10);
}

TEST(Matrix3x3_RotationAroundArbitraryAxis) {
    // 180 degree rotation around (1,1,0) normalized
    Vector3D axis = Vector3D(1, 1, 0).normalized();
    double angle = M_PI;
    Matrix3x3 rot = Matrix3x3::rotationAxis(axis, angle);
    
    // X axis should go to Y axis and vice versa
    Vector3D vx = Vector3D::unitX();
    Vector3D resultX = rot * vx;
    
    ASSERT_NEAR(0.0, resultX.x, 1e-10);
    ASSERT_NEAR(1.0, resultX.y, 1e-10);
    ASSERT_NEAR(0.0, resultX.z, 1e-10);
}

TEST(Matrix3x3_RotationPreservesLength) {
    Vector3D axis = Vector3D(1, 2, 3).normalized();
    double angle = 1.234;
    Matrix3x3 rot = Matrix3x3::rotationAxis(axis, angle);
    
    Vector3D v(5.0, 6.0, 7.0);
    Vector3D result = rot * v;
    
    ASSERT_NEAR(v.length(), result.length(), 1e-10);
}

TEST(Matrix3x3_RotationDeterminantIsOne) {
    Vector3D axis = Vector3D(1, 2, 3).normalized();
    double angle = 1.234;
    Matrix3x3 rot = Matrix3x3::rotationAxis(axis, angle);
    
    ASSERT_NEAR(1.0, rot.determinant(), 1e-10);
}

// ==================== Rotation Between Vectors ====================

TEST(Matrix3x3_RotationBetweenVectors_Parallel) {
    Vector3D from = Vector3D::unitX();
    Vector3D to = Vector3D::unitX();
    Matrix3x3 rot = Matrix3x3::rotationBetweenVectors(from, to);
    
    // Should be identity
    Vector3D result = rot * from;
    ASSERT_NEAR(to.x, result.x, 1e-10);
    ASSERT_NEAR(to.y, result.y, 1e-10);
    ASSERT_NEAR(to.z, result.z, 1e-10);
}

TEST(Matrix3x3_RotationBetweenVectors_Orthogonal) {
    Vector3D from = Vector3D::unitX();
    Vector3D to = Vector3D::unitY();
    Matrix3x3 rot = Matrix3x3::rotationBetweenVectors(from, to);
    
    Vector3D result = rot * from;
    ASSERT_NEAR(to.x, result.x, 1e-10);
    ASSERT_NEAR(to.y, result.y, 1e-10);
    ASSERT_NEAR(to.z, result.z, 1e-10);
}

TEST(Matrix3x3_RotationBetweenVectors_AntiParallel) {
    Vector3D from = Vector3D::unitX();
    Vector3D to = -Vector3D::unitX();
    Matrix3x3 rot = Matrix3x3::rotationBetweenVectors(from, to);
    
    Vector3D result = rot * from;
    ASSERT_NEAR(to.x, result.x, 1e-10);
    ASSERT_NEAR(to.y, result.y, 1e-10);
    ASSERT_NEAR(to.z, result.z, 1e-10);
}

TEST(Matrix3x3_RotationBetweenVectors_Arbitrary) {
    Vector3D from = Vector3D(1, 2, 3).normalized();
    Vector3D to = Vector3D(-2, 1, 4).normalized();
    Matrix3x3 rot = Matrix3x3::rotationBetweenVectors(from, to);
    
    Vector3D result = rot * from;
    ASSERT_NEAR(to.x, result.x, 1e-8);
    ASSERT_NEAR(to.y, result.y, 1e-8);
    ASSERT_NEAR(to.z, result.z, 1e-8);
}
