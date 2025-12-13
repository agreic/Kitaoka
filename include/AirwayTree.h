/**
 * @file AirwayTree.h
 * @brief Container class for the complete airway tree structure
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#ifndef AIRWAYTREE_H
#define AIRWAYTREE_H

#include "Branch.h"
#include "LungVolume.h"
#include "BoundingBox.h"
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <queue>

namespace Kitaoka {

/**
 * @brief Statistics about the airway tree
 */
struct TreeStatistics {
    size_t totalBranches = 0;
    size_t terminalBranches = 0;
    int maxGeneration = 0;
    double totalVolume = 0.0;
    double totalSurfaceArea = 0.0;
    double totalLength = 0.0;
    std::vector<size_t> branchesPerGeneration;
    std::vector<double> avgDiameterPerGeneration;
    std::vector<double> avgLengthPerGeneration;
};

/**
 * @brief Manages the complete bronchial tree structure
 */
class AirwayTree {
private:
    BranchPtr root_;
    std::vector<BranchPtr> allBranches_;
    std::map<int, std::vector<BranchPtr>> branchesByGeneration_;
    TreeStatistics stats_;
    bool statsValid_;

public:
    AirwayTree() : statsValid_(false) {}

    // Root access
    [[nodiscard]] BranchPtr getRoot() const { return root_; }
    
    void setRoot(BranchPtr root) {
        root_ = std::move(root);
        statsValid_ = false;
        rebuildIndex();
    }

    // Branch access
    [[nodiscard]] const std::vector<BranchPtr>& getAllBranches() const {
        return allBranches_;
    }

    [[nodiscard]] std::vector<BranchPtr> getBranchesAtGeneration(int gen) const {
        auto it = branchesByGeneration_.find(gen);
        if (it != branchesByGeneration_.end()) {
            return it->second;
        }
        return {};
    }

    [[nodiscard]] std::vector<BranchPtr> getTerminalBranches() const {
        std::vector<BranchPtr> terminals;
        for (const auto& branch : allBranches_) {
            if (!branch->hasChildren()) {
                terminals.push_back(branch);
            }
        }
        return terminals;
    }

    // Tree size
    [[nodiscard]] size_t size() const { return allBranches_.size(); }
    [[nodiscard]] bool empty() const { return !root_; }

    // Statistics
    [[nodiscard]] const TreeStatistics& getStatistics() {
        if (!statsValid_) {
            computeStatistics();
        }
        return stats_;
    }

    // Tree traversal
    void traversePreOrder(const std::function<void(BranchPtr)>& visitor) {
        if (root_) traversePreOrderImpl(root_, visitor);
    }

    void traversePostOrder(const std::function<void(BranchPtr)>& visitor) {
        if (root_) traversePostOrderImpl(root_, visitor);
    }

    void traverseBreadthFirst(const std::function<void(BranchPtr)>& visitor) {
        if (!root_) return;
        
        std::queue<BranchPtr> queue;
        queue.push(root_);
        
        while (!queue.empty()) {
            BranchPtr current = queue.front();
            queue.pop();
            
            visitor(current);
            
            if (current->majorChild) queue.push(current->majorChild);
            if (current->minorChild) queue.push(current->minorChild);
        }
    }

    // Find branches by criteria
    [[nodiscard]] std::vector<BranchPtr> findBranches(
        const std::function<bool(const BranchPtr&)>& predicate) const {
        
        std::vector<BranchPtr> result;
        for (const auto& branch : allBranches_) {
            if (predicate(branch)) {
                result.push_back(branch);
            }
        }
        return result;
    }

    // Get path from root to a branch
    [[nodiscard]] std::vector<BranchPtr> getPathToRoot(const BranchPtr& branch) const {
        std::vector<BranchPtr> path;
        BranchPtr current = branch;
        
        while (current) {
            path.push_back(current);
            auto parent = current->parent.lock();
            current = parent;
        }
        
        std::reverse(path.begin(), path.end());
        return path;
    }

    // Bounding box of entire tree
    [[nodiscard]] BoundingBox getBoundingBox() const {
        if (!root_) return BoundingBox();
        return root_->getSubtreeBoundingBox();
    }

    // Clear the tree
    void clear() {
        root_.reset();
        allBranches_.clear();
        branchesByGeneration_.clear();
        statsValid_ = false;
    }

    // Add a branch (used during construction)
    void addBranch(BranchPtr branch) {
        allBranches_.push_back(branch);
        branchesByGeneration_[branch->generation].push_back(branch);
        statsValid_ = false;
    }

    // Rebuild the index from the root
    void rebuildIndex() {
        allBranches_.clear();
        branchesByGeneration_.clear();
        
        if (root_) {
            traversePreOrder([this](BranchPtr branch) {
                allBranches_.push_back(branch);
                branchesByGeneration_[branch->generation].push_back(branch);
            });
        }
        
        statsValid_ = false;
    }

private:
    void traversePreOrderImpl(BranchPtr node, const std::function<void(BranchPtr)>& visitor) {
        visitor(node);
        if (node->majorChild) traversePreOrderImpl(node->majorChild, visitor);
        if (node->minorChild) traversePreOrderImpl(node->minorChild, visitor);
    }

    void traversePostOrderImpl(BranchPtr node, const std::function<void(BranchPtr)>& visitor) {
        if (node->majorChild) traversePostOrderImpl(node->majorChild, visitor);
        if (node->minorChild) traversePostOrderImpl(node->minorChild, visitor);
        visitor(node);
    }

    void computeStatistics() {
        stats_ = TreeStatistics();
        
        if (!root_) {
            statsValid_ = true;
            return;
        }

        int maxGen = 0;
        for (const auto& branch : allBranches_) {
            maxGen = std::max(maxGen, branch->generation);
        }
        stats_.maxGeneration = maxGen;

        stats_.branchesPerGeneration.resize(maxGen + 1, 0);
        stats_.avgDiameterPerGeneration.resize(maxGen + 1, 0.0);
        stats_.avgLengthPerGeneration.resize(maxGen + 1, 0.0);

        std::vector<double> diamSums(maxGen + 1, 0.0);
        std::vector<double> lenSums(maxGen + 1, 0.0);

        for (const auto& branch : allBranches_) {
            stats_.totalBranches++;
            stats_.totalVolume += branch->volume();
            stats_.totalSurfaceArea += branch->surfaceArea();
            stats_.totalLength += branch->length();
            
            int gen = branch->generation;
            stats_.branchesPerGeneration[gen]++;
            diamSums[gen] += branch->diameter;
            lenSums[gen] += branch->length();

            if (!branch->hasChildren()) {
                stats_.terminalBranches++;
            }
        }

        for (int g = 0; g <= maxGen; ++g) {
            if (stats_.branchesPerGeneration[g] > 0) {
                stats_.avgDiameterPerGeneration[g] = 
                    diamSums[g] / stats_.branchesPerGeneration[g];
                stats_.avgLengthPerGeneration[g] = 
                    lenSums[g] / stats_.branchesPerGeneration[g];
            }
        }

        statsValid_ = true;
    }
};

} // namespace Kitaoka

#endif // AIRWAYTREE_H
