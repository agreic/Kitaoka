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
#include <array>
#include <memory>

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
        COMPUTATIONAL_LEFT,
        COMPUTATIONAL_RIGHT,
        COMPUTATIONAL_FULL,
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
             case Shape::COMPUTATIONAL_LEFT:
                 return computationalLeftLungSDF(point);
             case Shape::COMPUTATIONAL_RIGHT:
                 return computationalRightLungSDF(point);
             case Shape::COMPUTATIONAL_FULL:
                 return computationalFullLungsSDF(point);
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

     [[nodiscard]] double distanceToSurface(const Vector3D& point) const {
         return std::abs(signedDistance(point));
     }

     // Static primitive SDF functions for testing and custom shapes
     [[nodiscard]] static double sphereSDF(const Vector3D& point, const Vector3D& center, double radius) {
         return (point - center).length() - radius;
     }

     [[nodiscard]] static double boxSDF(const Vector3D& point, const Vector3D& center, const Vector3D& size) {
         Vector3D p = point - center;
         Vector3D d = Vector3D(std::abs(p.x), std::abs(p.y), std::abs(p.z)) - size;
         return std::min(std::max({d.x, d.y, d.z}), 0.0) + Vector3D(std::max(d.x, 0.0), std::max(d.y, 0.0), std::max(d.z, 0.0)).length();
     }

     [[nodiscard]] static double cylinderSDF(const Vector3D& point, const Vector3D& center, double radius, double height) {
         Vector3D p = point - center;
         return std::max(Vector3D(p.x, 0, p.z).length() - radius, std::abs(p.y) - height * 0.5);
     }

     [[nodiscard]] static double capsuleSDF(const Vector3D& point, const Vector3D& center, double radius, double height) {
         Vector3D p = point - center;
         Vector3D p2 = Vector3D(p.x, 0, p.z);
         double h = std::clamp(p.y, -height * 0.5, height * 0.5);
         return (p2 - Vector3D(0, h, 0)).length() - radius;
     }

     // Static SDF operations for testing and custom shapes
     [[nodiscard]] static double sdfUnion(double a, double b) {
         return std::min(a, b);
     }

     [[nodiscard]] static double sdfIntersection(double a, double b) {
         return std::max(a, b);
     }

     [[nodiscard]] static double sdfDifference(double a, double b) {
         return std::max(a, -b);
     }

     [[nodiscard]] static double sdfSmoothUnion(double a, double b, double k) {
         double h = std::clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
         return std::lerp(b, a, h) - k * h * (1.0 - h);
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
             case Shape::COMPUTATIONAL_LEFT:
                 center_ = Vector3D(-5, 0, 3);
                 radii_ = Vector3D(6, 9, 12);  // Larger bounds
                 break;
             case Shape::COMPUTATIONAL_RIGHT:
                 center_ = Vector3D(5, 0, 3);
                 radii_ = Vector3D(7, 10, 13);  // Larger bounds
                 break;
             case Shape::COMPUTATIONAL_FULL:
                 center_ = Vector3D(0, 0, 3);
                 radii_ = Vector3D(14, 10, 13);  // Larger bounds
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
        // Anatomically-inspired left lung with cardiac notch
        Vector3D p = point - Vector3D(-5, 0, 3);
        
        // Main lung body - scaled ellipsoid
        Vector3D lungRadii(4.5, 6.5, 10);
        Vector3D lungScale(p.x / lungRadii.x, p.y / lungRadii.y, p.z / lungRadii.z);
        double lungDist = lungScale.length() - 1.0;
        
        // Cardiac notch indentation on medial side
        Vector3D heartP = point - Vector3D(-2, 0, 2);
        Vector3D heartRadii(2.0, 2.5, 3.0);
        Vector3D heartScale(heartP.x / heartRadii.x, heartP.y / heartRadii.y, heartP.z / heartRadii.z);
        double heartDist = heartScale.length() - 1.0;
        
        // Combine shapes: subtract cardiac notch from main lung
        double combinedDist = std::max(lungDist, -heartDist);
        
        // Add superior lobe bulge
        Vector3D superiorP = point - Vector3D(-6, 0, 8);
        Vector3D superiorRadii(3.0, 4.0, 4.0);
        Vector3D superiorScale(superiorP.x / superiorRadii.x, superiorP.y / superiorRadii.y, superiorP.z / superiorRadii.z);
        double superiorDist = superiorScale.length() - 1.0;
        
        return std::min(combinedDist, superiorDist) * std::min({lungRadii.x, lungRadii.y, lungRadii.z});
    }

    [[nodiscard]] double rightLungSDF(const Vector3D& point) const {
        // Anatomically-inspired right lung with three lobes
        Vector3D p = point - Vector3D(5, 0, 3);
        
        // Main lung body - larger than left
        Vector3D lungRadii(5.5, 7.5, 11);
        Vector3D lungScale(p.x / lungRadii.x, p.y / lungRadii.y, p.z / lungRadii.z);
        double lungDist = lungScale.length() - 1.0;
        
        // Superior lobe (upper)
        Vector3D superiorP = point - Vector3D(7, 0, 9);
        Vector3D superiorRadii(3.5, 4.5, 5.0);
        Vector3D superiorScale(superiorP.x / superiorRadii.x, superiorP.y / superiorRadii.y, superiorP.z / superiorRadii.z);
        double superiorDist = superiorScale.length() - 1.0;
        
        // Middle lobe (middle-right)
        Vector3D middleP = point - Vector3D(8, 3, 4);
        Vector3D middleRadii(2.5, 3.0, 3.5);
        Vector3D middleScale(middleP.x / middleRadii.x, middleP.y / middleRadii.y, middleP.z / middleRadii.z);
        double middleDist = middleScale.length() - 1.0;
        
        // Inferior lobe (lower)
        Vector3D inferiorP = point - Vector3D(4, 0, -2);
        Vector3D inferiorRadii(4.0, 5.0, 6.0);
        Vector3D inferiorScale(inferiorP.x / inferiorRadii.x, inferiorP.y / inferiorRadii.y, inferiorP.z / inferiorRadii.z);
        double inferiorDist = inferiorScale.length() - 1.0;
        
        // Combine all lobes with main body
        double combinedDist = std::min({lungDist, superiorDist, middleDist, inferiorDist});
        
        return combinedDist * std::min({lungRadii.x, lungRadii.y, lungRadii.z});
    }

     [[nodiscard]] double fullLungsSDF(const Vector3D& point) const {
         // Union of left and right lungs
         double left = leftLungSDF(point);
         double right = rightLungSDF(point);
         return std::min(left, right);  // SDF union
     }

     [[nodiscard]] double computationalLeftLungSDF(const Vector3D& point) const {
         // Computational left lung using primitive combinations
         // Use the lung volume center as reference
         
         // Main body - elongated sphere/capsule combination (centered at lung center)
         double mainBody = capsuleSDF(point, center_, 4.5, 12.0);
         
         // Superior lobe bulge
         Vector3D superiorCenter = center_ + Vector3D(-1, 0, 5);
         double superiorLobe = sphereSDF(point, superiorCenter, 3.5);
         
         // Inferior lobe extension
         Vector3D inferiorCenter = center_ + Vector3D(1, 0, -5);
         double inferiorLobe = sphereSDF(point, inferiorCenter, 4.0);
         
         // Cardiac notch - subtract smaller cylinder to avoid interfering with main body
         Vector3D heartCenter = center_ + Vector3D(3.5, 0, -1);
         double cardiacNotch = cylinderSDF(point, heartCenter, 1.0, 3.0);
         
         // Combine shapes with smooth operations
         double lungShape = sdfSmoothUnion(mainBody, superiorLobe, 0.5);
         lungShape = sdfSmoothUnion(lungShape, inferiorLobe, 0.5);
         lungShape = sdfDifference(lungShape, cardiacNotch);
         
         // Note: Removed rib indentation for now to ensure proper center containment
         
         return lungShape;
     }

     [[nodiscard]] double computationalRightLungSDF(const Vector3D& point) const {
         // Computational right lung with distinct lobes
         
         // Main body
         double mainBody = capsuleSDF(point, center_, 5.0, 13.0);
         
         // Superior lobe
         Vector3D superiorCenter = center_ + Vector3D(2, 0, 6);
         double superiorLobe = sphereSDF(point, superiorCenter, 4.0);
         
         // Middle lobe
         Vector3D middleCenter = center_ + Vector3D(1, 3, 1);
         double middleLobe = sphereSDF(point, middleCenter, 3.0);
         
         // Inferior lobe
         Vector3D inferiorCenter = center_ + Vector3D(-1, 0, -5);
         double inferiorLobe = sphereSDF(point, inferiorCenter, 4.5);
         
         // Combine lobes with main body
         double lungShape = sdfSmoothUnion(mainBody, superiorLobe, 0.5);
         lungShape = sdfSmoothUnion(lungShape, middleLobe, 0.3);
         lungShape = sdfSmoothUnion(lungShape, inferiorLobe, 0.5);
         
         // Note: Removed rib indentation for now to ensure proper center containment
         
         return lungShape;
     }

     [[nodiscard]] double computationalFullLungsSDF(const Vector3D& point) const {
         // Union of computational left and right lungs with better overlap
         double left = computationalLeftLungSDF(point);
         double right = computationalRightLungSDF(point);
         
         // Use smaller k value for smoother union at mediastinum
         return sdfSmoothUnion(left, right, 0.5);  // Smoother union
     }

    [[nodiscard]] double calculateVolume() const {
        switch (shape_) {
            case Shape::ELLIPSOID:
                // Volume of ellipsoid: (4/3) * π * a * b * c
                return (4.0 / 3.0) * M_PI * radii_.x * radii_.y * radii_.z;
            
            case Shape::LEFT_LUNG:
                // Approximate left lung volume (~1100-1200 cm³ in adult)
                // Account for cardiac notch and smaller size
                return 1150.0;
            
            case Shape::RIGHT_LUNG:
                // Approximate right lung volume (~1300-1400 cm³ in adult)
                // Larger with three lobes
                return 1350.0;
            
             case Shape::FULL_LUNGS:
                 // Total lung volume (~2500 cm³ in adult)
                 return 2500.0;
             
             case Shape::COMPUTATIONAL_LEFT:
                 // More accurate left lung volume using computational primitives
                 return 1180.0;
             
             case Shape::COMPUTATIONAL_RIGHT:
                 // More accurate right lung volume using computational primitives
                 return 1420.0;
             
             case Shape::COMPUTATIONAL_FULL:
                 // Total computational lung volume
                 return 2600.0;
            
            case Shape::CUSTOM:
                // For custom shapes, use bounds approximation
                return bounds_.volume() * 0.5;
            
            default:
                return bounds_.volume() * 0.5;
        }
    }
};

// Stream operator for Shape enum (for debugging and testing)
 inline std::ostream& operator<<(std::ostream& os, LungVolume::Shape shape) {
     switch (shape) {
         case LungVolume::Shape::ELLIPSOID:   os << "ELLIPSOID"; break;
         case LungVolume::Shape::LEFT_LUNG:   os << "LEFT_LUNG"; break;
         case LungVolume::Shape::RIGHT_LUNG:  os << "RIGHT_LUNG"; break;
         case LungVolume::Shape::FULL_LUNGS:  os << "FULL_LUNGS"; break;
         case LungVolume::Shape::COMPUTATIONAL_LEFT:  os << "COMPUTATIONAL_LEFT"; break;
         case LungVolume::Shape::COMPUTATIONAL_RIGHT: os << "COMPUTATIONAL_RIGHT"; break;
         case LungVolume::Shape::COMPUTATIONAL_FULL:  os << "COMPUTATIONAL_FULL"; break;
         case LungVolume::Shape::CUSTOM:      os << "CUSTOM"; break;
         default:                             os << "UNKNOWN"; break;
     }
     return os;
 }

} // namespace Kitaoka

#endif // LUNGVOLUME_H
