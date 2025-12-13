/**
 * @file Matrix3x3.h
 * @brief 3x3 Matrix class for rotations and transformations
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#ifndef MATRIX3X3_H
#define MATRIX3X3_H

#include "Vector3D.h"
#include <array>
#include <cmath>

namespace Kitaoka {

class Matrix3x3 {
private:
    std::array<std::array<double, 3>, 3> data_;

public:
    // Default constructor - identity matrix
    Matrix3x3() noexcept {
        data_ = {{
            {1.0, 0.0, 0.0},
            {0.0, 1.0, 0.0},
            {0.0, 0.0, 1.0}
        }};
    }

    // Constructor from values (row-major)
    Matrix3x3(double m00, double m01, double m02,
              double m10, double m11, double m12,
              double m20, double m21, double m22) noexcept {
        data_ = {{
            {m00, m01, m02},
            {m10, m11, m12},
            {m20, m21, m22}
        }};
    }

    // Element access
    double& operator()(size_t row, size_t col) {
        return data_[row][col];
    }

    double operator()(size_t row, size_t col) const {
        return data_[row][col];
    }

    // Matrix-vector multiplication
    [[nodiscard]] Vector3D operator*(const Vector3D& v) const noexcept {
        return Vector3D(
            data_[0][0] * v.x + data_[0][1] * v.y + data_[0][2] * v.z,
            data_[1][0] * v.x + data_[1][1] * v.y + data_[1][2] * v.z,
            data_[2][0] * v.x + data_[2][1] * v.y + data_[2][2] * v.z
        );
    }

    // Matrix-matrix multiplication
    [[nodiscard]] Matrix3x3 operator*(const Matrix3x3& m) const noexcept {
        Matrix3x3 result;
        for (size_t i = 0; i < 3; ++i) {
            for (size_t j = 0; j < 3; ++j) {
                result(i, j) = 0.0;
                for (size_t k = 0; k < 3; ++k) {
                    result(i, j) += data_[i][k] * m(k, j);
                }
            }
        }
        return result;
    }

    // Transpose
    [[nodiscard]] Matrix3x3 transpose() const noexcept {
        return Matrix3x3(
            data_[0][0], data_[1][0], data_[2][0],
            data_[0][1], data_[1][1], data_[2][1],
            data_[0][2], data_[1][2], data_[2][2]
        );
    }

    // Determinant
    [[nodiscard]] double determinant() const noexcept {
        return data_[0][0] * (data_[1][1] * data_[2][2] - data_[1][2] * data_[2][1])
             - data_[0][1] * (data_[1][0] * data_[2][2] - data_[1][2] * data_[2][0])
             + data_[0][2] * (data_[1][0] * data_[2][1] - data_[1][1] * data_[2][0]);
    }

    // Identity matrix
    static Matrix3x3 identity() noexcept {
        return Matrix3x3();
    }

    // Rotation matrix around X axis
    static Matrix3x3 rotationX(double angle) noexcept {
        double c = std::cos(angle);
        double s = std::sin(angle);
        return Matrix3x3(
            1.0, 0.0, 0.0,
            0.0,   c,  -s,
            0.0,   s,   c
        );
    }

    // Rotation matrix around Y axis
    static Matrix3x3 rotationY(double angle) noexcept {
        double c = std::cos(angle);
        double s = std::sin(angle);
        return Matrix3x3(
              c, 0.0,   s,
            0.0, 1.0, 0.0,
             -s, 0.0,   c
        );
    }

    // Rotation matrix around Z axis
    static Matrix3x3 rotationZ(double angle) noexcept {
        double c = std::cos(angle);
        double s = std::sin(angle);
        return Matrix3x3(
              c,  -s, 0.0,
              s,   c, 0.0,
            0.0, 0.0, 1.0
        );
    }

    // Rotation matrix around arbitrary axis (Rodrigues' rotation formula)
    static Matrix3x3 rotationAxis(const Vector3D& axis, double angle) {
        Vector3D n = axis.normalized();
        double c = std::cos(angle);
        double s = std::sin(angle);
        double t = 1.0 - c;

        return Matrix3x3(
            t * n.x * n.x + c,       t * n.x * n.y - s * n.z, t * n.x * n.z + s * n.y,
            t * n.x * n.y + s * n.z, t * n.y * n.y + c,       t * n.y * n.z - s * n.x,
            t * n.x * n.z - s * n.y, t * n.y * n.z + s * n.x, t * n.z * n.z + c
        );
    }

    // Create rotation matrix that rotates 'from' vector to 'to' vector
    static Matrix3x3 rotationBetweenVectors(const Vector3D& from, const Vector3D& to) {
        Vector3D f = from.normalized();
        Vector3D t = to.normalized();
        
        double dotProduct = f.dot(t);
        
        // Check if vectors are parallel
        if (dotProduct > 0.9999) {
            return identity();
        }
        
        // Check if vectors are anti-parallel
        if (dotProduct < -0.9999) {
            // Find perpendicular axis
            Vector3D perp = std::abs(f.x) < 0.9 ? Vector3D(1, 0, 0) : Vector3D(0, 1, 0);
            Vector3D axis = f.cross(perp).normalized();
            return rotationAxis(axis, M_PI);
        }
        
        Vector3D axis = f.cross(t);
        double angle = std::acos(std::clamp(dotProduct, -1.0, 1.0));
        return rotationAxis(axis, angle);
    }

    // Stream output
    friend std::ostream& operator<<(std::ostream& os, const Matrix3x3& m) {
        os << "[" << m(0,0) << ", " << m(0,1) << ", " << m(0,2) << "]\n"
           << "[" << m(1,0) << ", " << m(1,1) << ", " << m(1,2) << "]\n"
           << "[" << m(2,0) << ", " << m(2,1) << ", " << m(2,2) << "]";
        return os;
    }
};

} // namespace Kitaoka

#endif // MATRIX3X3_H
