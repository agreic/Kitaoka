/**
 * @file LungVolume.h
 * @brief Lung volume representation for volume-filling algorithm
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#ifndef LUNGVOLUME_H
#define LUNGVOLUME_H

#include "Vector3D.h"
#include "BoundingBox.h"
#include "Matrix3x3.h"
#include <vector>
#include <functional>
#include <iostream>

namespace Kitaoka {

/**
 * @brief Represents the lung volume boundary for the Kitaoka algorithm
 * 
 * The lung is modeled as a 3D volume that can be:
 * - A simple ellipsoid (for initial testing)
 * - A more anatomically accurate shape
 * - Defined by a signed distance function
 */
class LungVolume {
public:
    enum class Shape {
        ELLIPSOID,
        LEFT_LUNG,
        RIGHT_LUNG,
        FULL_LUNGS,
        CUSTOM
    };

private:
    Shape shape_;
    BoundingBox bounds_;
    Vector3D center_;
    Vector3D radii_;  // Semi-axes for ellipsoid
    
    // For custom shapes
    std::function<double(const Vector3D&)> signedDistanceFunction_;

public:
    // Constructors
    LungVolume() : shape_(Shape::ELLIPSOID), center_(0, 0, 0), radii_(7, 10, 15) {
        updateBounds();
    }

    explicit LungVolume(Shape shape) : shape_(shape) {
        initializeShape();
    }

    // Ellipsoid constructor
    LungVolume(const Vector3D& center, const Vector3D& radii)
        : shape_(Shape::ELLIPSOID), center_(center), radii_(radii) {
        updateBounds();
    }

    // Custom SDF constructor
    LungVolume(std::function<double(const Vector3D&)> sdf, const BoundingBox& bounds)
        : shape_(Shape::CUSTOM), bounds_(bounds), signedDistanceFunction_(std::move(sdf)) {
        center_ = bounds_.center();
    }

    // Getters
    [[nodiscard]] Shape getShape() const { return shape_; }
    [[nodiscard]] const BoundingBox& getBounds() const { return bounds_; }
    [[nodiscard]] const Vector3D& getCenter() const { return center_; }
    [[nodiscard]] const Vector3D& getRadii() const { return radii_; }
    [[nodiscard]] double getVolume() const { return calculateVolume(); }

    // Signed distance function (negative inside, positive outside)
    [[nodiscard]] double signedDistance(const Vector3D& point) const {
        switch (shape_) {
            case Shape::ELLIPSOID:
                return ellipsoidSDF(point);
            case Shape::LEFT_LUNG:
                return leftLungSDF(point);
            case Shape::RIGHT_LUNG:
                return rightLungSDF(point);
            case Shape::FULL_LUNGS:
                return fullLungsSDF(point);
            case Shape::CUSTOM:
                return signedDistanceFunction_ ? signedDistanceFunction_(point) : 0.0;
            default:
                return 0.0;
        }
    }

    // Check if point is inside the lung volume
    [[nodiscard]] bool contains(const Vector3D& point) const {
        return signedDistance(point) < 0.0;
    }

    // Distance to surface (always positive)
    [[nodiscard]] double distanceToSurface(const Vector3D& point) const {
        return std::abs(signedDistance(point));
    }

    // Get surface normal at a point (approximate via gradient)
    [[nodiscard]] Vector3D surfaceNormal(const Vector3D& point) const {
        constexpr double h = 1e-4;
        Vector3D normal(
            signedDistance(point + Vector3D(h, 0, 0)) - signedDistance(point - Vector3D(h, 0, 0)),
            signedDistance(point + Vector3D(0, h, 0)) - signedDistance(point - Vector3D(0, h, 0)),
            signedDistance(point + Vector3D(0, 0, h)) - signedDistance(point - Vector3D(0, 0, h))
        );
        double len = normal.length();
        return len > 1e-12 ? normal / len : Vector3D::unitZ();
    }

    // Subdivide volume for hierarchical space filling
    [[nodiscard]] std::pair<BoundingBox, BoundingBox> subdivideVolume(
        const BoundingBox& region, const Vector3D& direction) const {
        
        // Find the axis most aligned with the direction
        int axis = 0;
        double maxDot = std::abs(direction.x);
        if (std::abs(direction.y) > maxDot) { axis = 1; maxDot = std::abs(direction.y); }
        if (std::abs(direction.z) > maxDot) { axis = 2; }

        Vector3D splitPoint = region.center();
        Vector3D newMin1 = region.min();
        Vector3D newMax1 = region.max();
        Vector3D newMin2 = region.min();
        Vector3D newMax2 = region.max();

        // Split along the chosen axis
        switch (axis) {
            case 0:
                newMax1.x = splitPoint.x;
                newMin2.x = splitPoint.x;
                break;
            case 1:
                newMax1.y = splitPoint.y;
                newMin2.y = splitPoint.y;
                break;
            case 2:
                newMax1.z = splitPoint.z;
                newMin2.z = splitPoint.z;
                break;
        }

        return {BoundingBox(newMin1, newMax1), BoundingBox(newMin2, newMax2)};
    }

private:
    void initializeShape() {
        switch (shape_) {
            case Shape::ELLIPSOID:
                center_ = Vector3D(0, 0, 0);
                radii_ = Vector3D(7, 10, 15);  // cm
                break;
            case Shape::LEFT_LUNG:
                center_ = Vector3D(-7, 0, 5);
                radii_ = Vector3D(5, 8, 12);
                break;
            case Shape::RIGHT_LUNG:
                center_ = Vector3D(7, 0, 5);
                radii_ = Vector3D(6, 9, 12);
                break;
            case Shape::FULL_LUNGS:
                center_ = Vector3D(0, 0, 5);
                radii_ = Vector3D(14, 10, 13);
                break;
            default:
                center_ = Vector3D(0, 0, 0);
                radii_ = Vector3D(1, 1, 1);
        }
        updateBounds();
    }

    void updateBounds() {
        bounds_ = BoundingBox(
            center_ - radii_,
            center_ + radii_
        );
    }

    [[nodiscard]] double ellipsoidSDF(const Vector3D& point) const {
        Vector3D normalized = point - center_;
        normalized.x /= radii_.x;
        normalized.y /= radii_.y;
        normalized.z /= radii_.z;
        
        if (normalized.lengthSquared() < 1e-24) {
            return -std::min({radii_.x, radii_.y, radii_.z});
        }
        
        // Approximate SDF for ellipsoid
        double k0 = normalized.length();
        
        return (k0 - 1.0) * std::min({radii_.x, radii_.y, radii_.z});
    }

    [[nodiscard]] double leftLungSDF(const Vector3D& point) const {
        // Simplified left lung - smaller due to heart
        Vector3D localCenter(-6, 0, 5);
        Vector3D localRadii(4.5, 7, 11);
        
        Vector3D normalized = point - localCenter;
        normalized.x /= localRadii.x;
        normalized.y /= localRadii.y;
        normalized.z /= localRadii.z;
        
        double k = normalized.length();
        return (k - 1.0) * std::min({localRadii.x, localRadii.y, localRadii.z});
    }

    [[nodiscard]] double rightLungSDF(const Vector3D& point) const {
        // Simplified right lung - larger, three lobes
        Vector3D localCenter(6, 0, 5);
        Vector3D localRadii(5.5, 8, 11);
        
        Vector3D normalized = point - localCenter;
        normalized.x /= localRadii.x;
        normalized.y /= localRadii.y;
        normalized.z /= localRadii.z;
        
        double k = normalized.length();
        return (k - 1.0) * std::min({localRadii.x, localRadii.y, localRadii.z});
    }

    [[nodiscard]] double fullLungsSDF(const Vector3D& point) const {
        // Union of left and right lungs
        double left = leftLungSDF(point);
        double right = rightLungSDF(point);
        return std::min(left, right);  // SDF union
    }

    [[nodiscard]] double calculateVolume() const {
        // Volume of ellipsoid: (4/3) * π * a * b * c
        if (shape_ == Shape::ELLIPSOID) {
            return (4.0 / 3.0) * M_PI * radii_.x * radii_.y * radii_.z;
        }
        // For other shapes, use numerical integration or approximation
        return bounds_.volume() * 0.5;  // Rough approximation
    }
};

// Stream operator for Shape enum (for debugging and testing)
inline std::ostream& operator<<(std::ostream& os, LungVolume::Shape shape) {
    switch (shape) {
        case LungVolume::Shape::ELLIPSOID:   os << "ELLIPSOID"; break;
        case LungVolume::Shape::LEFT_LUNG:   os << "LEFT_LUNG"; break;
        case LungVolume::Shape::RIGHT_LUNG:  os << "RIGHT_LUNG"; break;
        case LungVolume::Shape::FULL_LUNGS:  os << "FULL_LUNGS"; break;
        case LungVolume::Shape::CUSTOM:      os << "CUSTOM"; break;
        default:                             os << "UNKNOWN"; break;
    }
    return os;
}

} // namespace Kitaoka

#endif // LUNGVOLUME_H
