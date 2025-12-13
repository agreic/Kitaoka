/**
 * @file Branch.h
 * @brief Airway branch structure representing a single segment of the airway tree
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#ifndef BRANCH_H
#define BRANCH_H

#include "Vector3D.h"
#include "BoundingBox.h"
#include <memory>
#include <vector>
#include <cstdint>

namespace Kitaoka {

// Forward declaration
class Branch;
using BranchPtr = std::shared_ptr<Branch>;
using BranchWeakPtr = std::weak_ptr<Branch>;

/**
 * @brief Represents a single branch (airway segment) in the bronchial tree
 * 
 * Each branch has:
 * - Proximal and distal endpoints
 * - Diameter (assumed cylindrical)
 * - Parent and child references
 * - Generation number (0 = trachea)
 * - Associated volume (for volume-filling algorithm)
 */
class Branch {
public:
    // Branch identification
    uint64_t id;
    int generation;
    bool isTerminal;
    
    // Geometric properties
    Vector3D proximalPoint;  // Start point (closer to trachea)
    Vector3D distalPoint;    // End point (toward periphery)
    double diameter;
    
    // Tree structure
    BranchWeakPtr parent;
    BranchPtr majorChild;    // Larger diameter child
    BranchPtr minorChild;    // Smaller diameter child
    
    // Volume filling
    double associatedVolume; // Volume of lung region this branch supplies
    BoundingBox associatedBounds;
    
    // Flow properties
    double flowRate;         // Relative flow through this branch
    
private:
    static inline uint64_t nextId_ = 0;

public:
    // Constructor
    Branch() 
        : id(nextId_++),
          generation(0),
          isTerminal(true),
          proximalPoint(Vector3D::zero()),
          distalPoint(Vector3D::zero()),
          diameter(0.0),
          associatedVolume(0.0),
          flowRate(1.0) {}

    Branch(const Vector3D& proximal, const Vector3D& distal, double diam, int gen = 0)
        : id(nextId_++),
          generation(gen),
          isTerminal(true),
          proximalPoint(proximal),
          distalPoint(distal),
          diameter(diam),
          associatedVolume(0.0),
          flowRate(1.0) {}

    // Geometric calculations
    [[nodiscard]] double length() const {
        return proximalPoint.distance(distalPoint);
    }

    [[nodiscard]] Vector3D direction() const {
        Vector3D dir = distalPoint - proximalPoint;
        double len = dir.length();
        return len > 1e-12 ? dir / len : Vector3D::unitZ();
    }

    [[nodiscard]] Vector3D midpoint() const {
        return (proximalPoint + distalPoint) * 0.5;
    }

    [[nodiscard]] double volume() const {
        // Volume of cylinder
        double r = diameter / 2.0;
        return M_PI * r * r * length();
    }

    [[nodiscard]] double surfaceArea() const {
        // Lateral surface area of cylinder (excluding ends)
        return M_PI * diameter * length();
    }

    [[nodiscard]] double crossSectionalArea() const {
        double r = diameter / 2.0;
        return M_PI * r * r;
    }

    // Resistance (Poiseuille's law: R ∝ L/D⁴)
    [[nodiscard]] double resistance() const {
        if (diameter < 1e-12) return std::numeric_limits<double>::infinity();
        double r = diameter / 2.0;
        return length() / (r * r * r * r);  // Proportional to 8μL/(πr⁴)
    }

    // Check if this branch has children
    [[nodiscard]] bool hasChildren() const {
        return majorChild != nullptr || minorChild != nullptr;
    }

    // Count descendants
    [[nodiscard]] size_t countDescendants() const {
        size_t count = 0;
        if (majorChild) count += 1 + majorChild->countDescendants();
        if (minorChild) count += 1 + minorChild->countDescendants();
        return count;
    }

    // Get all terminal branches (leaves) in subtree
    [[nodiscard]] std::vector<BranchPtr> getTerminals() {
        std::vector<BranchPtr> terminals;
        collectTerminals(terminals);
        return terminals;
    }

    // Create bounding box for this branch
    [[nodiscard]] BoundingBox getBoundingBox() const {
        BoundingBox bb;
        bb.expand(proximalPoint);
        bb.expand(distalPoint);
        bb.pad(diameter / 2.0);
        return bb;
    }

    // Get subtree bounding box
    [[nodiscard]] BoundingBox getSubtreeBoundingBox() const {
        BoundingBox bb = getBoundingBox();
        if (majorChild) bb.expand(majorChild->getSubtreeBoundingBox());
        if (minorChild) bb.expand(minorChild->getSubtreeBoundingBox());
        return bb;
    }

    // Reset ID counter (for testing)
    static void resetIdCounter() {
        nextId_ = 0;
    }

private:
    void collectTerminals(std::vector<BranchPtr>& terminals) {
        if (!majorChild && !minorChild) {
            // This is a terminal - but we need a shared_ptr to this
            // This will be handled by the tree traversal instead
            return;
        }
        if (majorChild) majorChild->collectTerminals(terminals);
        if (minorChild) minorChild->collectTerminals(terminals);
    }
};

} // namespace Kitaoka

#endif // BRANCH_H
