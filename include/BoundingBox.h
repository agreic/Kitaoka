/**
 * @file BoundingBox.h
 * @brief Axis-aligned bounding box for spatial operations
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#ifndef BOUNDINGBOX_H
#define BOUNDINGBOX_H

#include "Vector3D.h"
#include <limits>
#include <algorithm>

namespace Kitaoka {

class BoundingBox {
private:
    Vector3D min_;
    Vector3D max_;
    bool initialized_;

public:
    // Default constructor - empty bounding box
    BoundingBox() noexcept
        : min_(std::numeric_limits<double>::max(),
               std::numeric_limits<double>::max(),
               std::numeric_limits<double>::max()),
          max_(std::numeric_limits<double>::lowest(),
               std::numeric_limits<double>::lowest(),
               std::numeric_limits<double>::lowest()),
          initialized_(false) {}

    // Constructor from min/max points
    BoundingBox(const Vector3D& minPoint, const Vector3D& maxPoint) noexcept
        : min_(minPoint), max_(maxPoint), initialized_(true) {}

    // Getters
    [[nodiscard]] const Vector3D& min() const noexcept { return min_; }
    [[nodiscard]] const Vector3D& max() const noexcept { return max_; }
    [[nodiscard]] bool isInitialized() const noexcept { return initialized_; }

    // Center of bounding box
    [[nodiscard]] Vector3D center() const noexcept {
        return (min_ + max_) * 0.5;
    }

    // Dimensions
    [[nodiscard]] Vector3D dimensions() const noexcept {
        return max_ - min_;
    }

    // Size (alias for dimensions)
    [[nodiscard]] Vector3D size() const noexcept {
        return dimensions();
    }

    // Volume
    [[nodiscard]] double volume() const noexcept {
        Vector3D dim = dimensions();
        return dim.x * dim.y * dim.z;
    }

    // Expand to include a point
    void expand(const Vector3D& point) noexcept {
        min_.x = std::min(min_.x, point.x);
        min_.y = std::min(min_.y, point.y);
        min_.z = std::min(min_.z, point.z);
        max_.x = std::max(max_.x, point.x);
        max_.y = std::max(max_.y, point.y);
        max_.z = std::max(max_.z, point.z);
        initialized_ = true;
    }

    // Expand to include another bounding box
    void expand(const BoundingBox& other) noexcept {
        if (!other.initialized_) return;
        expand(other.min_);
        expand(other.max_);
    }

    // Check if point is inside
    [[nodiscard]] bool contains(const Vector3D& point) const noexcept {
        return point.x >= min_.x && point.x <= max_.x &&
               point.y >= min_.y && point.y <= max_.y &&
               point.z >= min_.z && point.z <= max_.z;
    }

    // Check if intersects with another bounding box
    [[nodiscard]] bool intersects(const BoundingBox& other) const noexcept {
        return !(max_.x < other.min_.x || min_.x > other.max_.x ||
                 max_.y < other.min_.y || min_.y > other.max_.y ||
                 max_.z < other.min_.z || min_.z > other.max_.z);
    }

    // Subdivide into octants
    [[nodiscard]] std::array<BoundingBox, 8> subdivide() const {
        Vector3D c = center();
        std::array<BoundingBox, 8> octants;
        
        octants[0] = BoundingBox(min_, c);
        octants[1] = BoundingBox(Vector3D(c.x, min_.y, min_.z), Vector3D(max_.x, c.y, c.z));
        octants[2] = BoundingBox(Vector3D(min_.x, c.y, min_.z), Vector3D(c.x, max_.y, c.z));
        octants[3] = BoundingBox(Vector3D(c.x, c.y, min_.z), Vector3D(max_.x, max_.y, c.z));
        octants[4] = BoundingBox(Vector3D(min_.x, min_.y, c.z), Vector3D(c.x, c.y, max_.z));
        octants[5] = BoundingBox(Vector3D(c.x, min_.y, c.z), Vector3D(max_.x, c.y, max_.z));
        octants[6] = BoundingBox(Vector3D(min_.x, c.y, c.z), Vector3D(c.x, max_.y, max_.z));
        octants[7] = BoundingBox(c, max_);
        
        return octants;
    }

    // Get corner points
    [[nodiscard]] std::array<Vector3D, 8> corners() const {
        return {{
            Vector3D(min_.x, min_.y, min_.z),
            Vector3D(max_.x, min_.y, min_.z),
            Vector3D(min_.x, max_.y, min_.z),
            Vector3D(max_.x, max_.y, min_.z),
            Vector3D(min_.x, min_.y, max_.z),
            Vector3D(max_.x, min_.y, max_.z),
            Vector3D(min_.x, max_.y, max_.z),
            Vector3D(max_.x, max_.y, max_.z)
        }};
    }

    // Pad the bounding box
    void pad(double padding) noexcept {
        Vector3D p(padding, padding, padding);
        min_ -= p;
        max_ += p;
    }

    // Create padded copy
    [[nodiscard]] BoundingBox padded(double padding) const noexcept {
        BoundingBox result = *this;
        result.pad(padding);
        return result;
    }

    // Stream output
    friend std::ostream& operator<<(std::ostream& os, const BoundingBox& bb) {
        os << "BoundingBox[min=" << bb.min_ << ", max=" << bb.max_ << "]";
        return os;
    }
};

} // namespace Kitaoka

#endif // BOUNDINGBOX_H
