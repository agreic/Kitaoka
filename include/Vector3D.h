/**
 * @file Vector3D.h
 * @brief 3D Vector class with mathematical operations
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#ifndef VECTOR3D_H
#define VECTOR3D_H

#include <cmath>
#include <array>
#include <stdexcept>
#include <iostream>

namespace Kitaoka {

class Vector3D {
public:
    double x, y, z;

    // Constructors
    constexpr Vector3D() noexcept : x(0.0), y(0.0), z(0.0) {}
    constexpr Vector3D(double x_, double y_, double z_) noexcept : x(x_), y(y_), z(z_) {}
    constexpr Vector3D(const Vector3D&) noexcept = default;
    constexpr Vector3D& operator=(const Vector3D&) noexcept = default;

    // Array-like access
    constexpr double& operator[](size_t i) {
        switch(i) {
            case 0: return x;
            case 1: return y;
            case 2: return z;
            default: throw std::out_of_range("Vector3D index out of range");
        }
    }

    constexpr double operator[](size_t i) const {
        switch(i) {
            case 0: return x;
            case 1: return y;
            case 2: return z;
            default: throw std::out_of_range("Vector3D index out of range");
        }
    }

    // Arithmetic operators
    constexpr Vector3D operator+(const Vector3D& v) const noexcept {
        return Vector3D(x + v.x, y + v.y, z + v.z);
    }

    constexpr Vector3D operator-(const Vector3D& v) const noexcept {
        return Vector3D(x - v.x, y - v.y, z - v.z);
    }

    constexpr Vector3D operator*(double scalar) const noexcept {
        return Vector3D(x * scalar, y * scalar, z * scalar);
    }

    constexpr Vector3D operator/(double scalar) const {
        if (scalar == 0.0) throw std::runtime_error("Division by zero");
        return Vector3D(x / scalar, y / scalar, z / scalar);
    }

    constexpr Vector3D operator-() const noexcept {
        return Vector3D(-x, -y, -z);
    }

    // Compound assignment operators
    constexpr Vector3D& operator+=(const Vector3D& v) noexcept {
        x += v.x; y += v.y; z += v.z;
        return *this;
    }

    constexpr Vector3D& operator-=(const Vector3D& v) noexcept {
        x -= v.x; y -= v.y; z -= v.z;
        return *this;
    }

    constexpr Vector3D& operator*=(double scalar) noexcept {
        x *= scalar; y *= scalar; z *= scalar;
        return *this;
    }

    constexpr Vector3D& operator/=(double scalar) {
        if (scalar == 0.0) throw std::runtime_error("Division by zero");
        x /= scalar; y /= scalar; z /= scalar;
        return *this;
    }

    // Comparison operators
    constexpr bool operator==(const Vector3D& v) const noexcept {
        return x == v.x && y == v.y && z == v.z;
    }

    constexpr bool operator!=(const Vector3D& v) const noexcept {
        return !(*this == v);
    }

    // Vector operations
    [[nodiscard]] constexpr double dot(const Vector3D& v) const noexcept {
        return x * v.x + y * v.y + z * v.z;
    }

    [[nodiscard]] constexpr Vector3D cross(const Vector3D& v) const noexcept {
        return Vector3D(
            y * v.z - z * v.y,
            z * v.x - x * v.z,
            x * v.y - y * v.x
        );
    }

    [[nodiscard]] constexpr double lengthSquared() const noexcept {
        return x * x + y * y + z * z;
    }

    [[nodiscard]] double length() const noexcept {
        return std::sqrt(lengthSquared());
    }

    [[nodiscard]] Vector3D normalized() const {
        double len = length();
        if (len < 1e-12) {
            throw std::runtime_error("Cannot normalize zero vector");
        }
        return *this / len;
    }

    void normalize() {
        double len = length();
        if (len < 1e-12) {
            throw std::runtime_error("Cannot normalize zero vector");
        }
        *this /= len;
    }

    [[nodiscard]] constexpr double distanceSquared(const Vector3D& v) const noexcept {
        return (*this - v).lengthSquared();
    }

    [[nodiscard]] double distance(const Vector3D& v) const noexcept {
        return (*this - v).length();
    }

    // Angle between vectors (in radians)
    [[nodiscard]] double angleTo(const Vector3D& v) const {
        double dotProduct = this->dot(v);
        double lengths = this->length() * v.length();
        if (lengths < 1e-12) return 0.0;
        double cosAngle = std::clamp(dotProduct / lengths, -1.0, 1.0);
        return std::acos(cosAngle);
    }

    // Linear interpolation
    [[nodiscard]] constexpr Vector3D lerp(const Vector3D& v, double t) const noexcept {
        return *this * (1.0 - t) + v * t;
    }

    // Check if approximately equal (for floating-point comparison)
    [[nodiscard]] bool approxEquals(const Vector3D& v, double epsilon = 1e-9) const noexcept {
        return std::abs(x - v.x) < epsilon &&
               std::abs(y - v.y) < epsilon &&
               std::abs(z - v.z) < epsilon;
    }

    // Static factory methods
    static constexpr Vector3D zero() noexcept { return Vector3D(0.0, 0.0, 0.0); }
    static constexpr Vector3D unitX() noexcept { return Vector3D(1.0, 0.0, 0.0); }
    static constexpr Vector3D unitY() noexcept { return Vector3D(0.0, 1.0, 0.0); }
    static constexpr Vector3D unitZ() noexcept { return Vector3D(0.0, 0.0, 1.0); }

    // Stream output
    friend std::ostream& operator<<(std::ostream& os, const Vector3D& v) {
        os << "(" << v.x << ", " << v.y << ", " << v.z << ")";
        return os;
    }
};

// Non-member operator for scalar * vector
constexpr Vector3D operator*(double scalar, const Vector3D& v) noexcept {
    return v * scalar;
}

} // namespace Kitaoka

#endif // VECTOR3D_H
