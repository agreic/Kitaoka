/**
 * @file KitaokaGenerator.h
 * @brief Kitaoka airway tree generation algorithm
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 *
 * Based on: Kitaoka, Takaki, and Suki. "A three-dimensional model of the
 * human airway tree." J. Appl. Physiol. 87(6): 2207-2217, 1999.
 */

#ifndef KITAOKAGENERATOR_H
#define KITAOKAGENERATOR_H

#include "AirwayTree.h"
#include "Branch.h"
#include "LungVolume.h"
#include "KitaokaParameters.h"
#include "Matrix3x3.h"
#include "Random.h"
#include <memory>
#include <queue>
#include <functional>

namespace Kitaoka {

using ProgressCallback = std::function<void(size_t branchesGenerated, size_t queueSize)>;

struct RegionInfo {
    BoundingBox bounds;
    double volume;
    Vector3D centroid;

    RegionInfo() : volume(0) {}
    RegionInfo(const BoundingBox& b, double v)
        : bounds(b), volume(v), centroid(b.center()) {}
};

struct BranchTask {
    BranchPtr parent;
    Vector3D startPoint;
    Vector3D direction;
    double diameter;
    double flowRate;
    int generation;
    RegionInfo region;
    Vector3D branchingPlaneNormal;
    bool isMajor;

    bool operator<(const BranchTask& other) const {
        return flowRate < other.flowRate;
    }
};

class KitaokaGenerator {
private:
    KitaokaParameters params_;
    LungVolume lungVolume_;
    Random random_;
    ProgressCallback progressCallback_;
    size_t branchesGenerated_;
    size_t failedBranches_;
    double failedFlowRate_;
    bool cancelled_;

    // Safe normalization that returns a fallback vector instead of throwing
    static Vector3D safeNormalize(const Vector3D& v, const Vector3D& fallback = Vector3D::unitZ()) {
        double len = v.length();
        if (len < 1e-12) {
            return fallback;
        }
        return v / len;
    }

    // Safe cross product with normalization
    static Vector3D safeCrossNormalized(const Vector3D& a, const Vector3D& b, const Vector3D& fallback = Vector3D::unitZ()) {
        Vector3D cross = a.cross(b);
        double len = cross.length();
        if (len < 1e-12) {
            return fallback;
        }
        return cross / len;
    }

public:
    explicit KitaokaGenerator(const KitaokaParameters& params = KitaokaParameters::defaultHuman())
        : params_(params), branchesGenerated_(0), failedBranches_(0),
          failedFlowRate_(0), cancelled_(false) {
        params_.validate();
        if (params_.randomSeed != 0) {
            random_.seed(params_.randomSeed);
        }
    }

    void setLungVolume(const LungVolume& volume) { lungVolume_ = volume; }
    void setProgressCallback(ProgressCallback callback) { progressCallback_ = std::move(callback); }
    void cancel() { cancelled_ = true; }

    [[nodiscard]] const KitaokaParameters& getParameters() const { return params_; }
    void setParameters(const KitaokaParameters& params) {
        params_ = params;
        params_.validate();
    }

    [[nodiscard]] double getFailedFlowRate() const { return failedFlowRate_; }
    [[nodiscard]] size_t getFailedBranchCount() const { return failedBranches_; }

    [[nodiscard]] std::unique_ptr<AirwayTree> generate(
        const Vector3D& tracheaStart = Vector3D(0, 0, 20),
        const Vector3D& tracheaDirection = Vector3D(0, 0, -1)) {

        cancelled_ = false;
        branchesGenerated_ = 0;
        failedBranches_ = 0;
        failedFlowRate_ = 0.0;
        Branch::resetIdCounter();

        auto tree = std::make_unique<AirwayTree>();

        Vector3D direction = tracheaDirection.normalized();
        Vector3D tracheaEnd = tracheaStart + direction * params_.initialLength;

        auto trachea = std::make_shared<Branch>(
            tracheaStart, tracheaEnd, params_.initialDiameter, 0);
        trachea->isTerminal = true;
        trachea->associatedVolume = lungVolume_.getVolume();
        trachea->associatedBounds = lungVolume_.getBounds();

        tree->setRoot(trachea);
        branchesGenerated_++;

        std::priority_queue<BranchTask> taskQueue;
        RegionInfo initialRegion(lungVolume_.getBounds(), lungVolume_.getVolume());
        Vector3D initialPlaneNormal = findPerpendicular(direction);

        addBifurcationTasks(taskQueue, trachea, 1.0, initialRegion, initialPlaneNormal);

        while (!taskQueue.empty() && !cancelled_) {
            // Simplified memory management
            if (checkMemoryLimits(taskQueue)) break;

            BranchTask task = taskQueue.top();
            taskQueue.pop();

            if (!shouldContinueBranching(task)) continue;

            BranchPtr newBranch = createBranch(task);
            if (!newBranch) {
                failedBranches_++;
                failedFlowRate_ += task.flowRate;
                continue;
            }

            tree->addBranch(newBranch);
            branchesGenerated_++;

            if (task.parent) {
                task.parent->isTerminal = false;
                if (task.isMajor) {
                    task.parent->majorChild = newBranch;
                } else {
                    task.parent->minorChild = newBranch;
                }
                newBranch->parent = task.parent;
            }

            addBifurcationTasks(taskQueue, newBranch, task.flowRate,
                               task.region, task.branchingPlaneNormal);

            if (progressCallback_) {
                progressCallback_(branchesGenerated_, taskQueue.size());
            }
        }

        tree->rebuildIndex();
        return tree;
    }

    [[nodiscard]] std::unique_ptr<AirwayTree> generateSymmetric(
        const Vector3D& tracheaStart = Vector3D(0, 0, 20),
        const Vector3D& tracheaDirection = Vector3D(0, 0, -1)) {
        KitaokaParameters oldParams = params_;
        params_ = KitaokaParameters::symmetric();
        auto tree = generate(tracheaStart, tracheaDirection);
        params_ = oldParams;
        return tree;
    }

private:
    // Simplified memory management
    bool checkMemoryLimits(std::priority_queue<BranchTask>& queue) {
        constexpr size_t MAX_BRANCHES = 50000;
        constexpr size_t QUEUE_LIMIT = MAX_BRANCHES / 2;
        
        if (branchesGenerated_ >= MAX_BRANCHES) {
            std::cout << "Memory limit reached: Stopping at " << branchesGenerated_ 
                      << " branches to prevent system crash\n";
            cancelled_ = true;
            return true;
        }
        
        if (queue.size() > MAX_BRANCHES) {
            std::cout << "Queue overflow: performing cleanup\n";
            std::priority_queue<BranchTask> newQueue;
            for (size_t i = 0; i < QUEUE_LIMIT && !queue.empty(); ++i) {
                newQueue.push(queue.top());
                queue.pop();
            }
            queue.swap(newQueue);
        }
        
        return false;
    }

    bool shouldContinueBranching(const BranchTask& task) const {
        if (task.flowRate < params_.flowThreshold) return false;
        if (task.generation > params_.maxGeneration) return false;
        if (task.diameter < params_.minimumDiameter) return false;
        if (params_.useVolumeFilling && task.region.volume < params_.minimumVolume) return false;
        return true;
    }

    BranchPtr createBranch(const BranchTask& task) {
        Vector3D direction = task.direction.normalized();
        double lengthToDiamRatio = params_.lengthToDiameterRatio;

        if (params_.enableRule7a) {
            lengthToDiamRatio = applyRule7a(task, lengthToDiamRatio);
        }

        if (params_.randomizeLengthRatio) {
            lengthToDiamRatio += random_.normal(0.0, params_.lengthRatioSD);
            lengthToDiamRatio = std::max(lengthToDiamRatio, 1.0);
        }

        double length = task.diameter * lengthToDiamRatio;
        Vector3D endPoint = task.startPoint + direction * length;

        if (params_.useVolumeFilling && !lungVolume_.contains(endPoint)) {
            double maxLen = findMaxLengthInVolume(task.startPoint, direction, length);
            if (maxLen < task.diameter * 1.0) return nullptr;
            length = maxLen;
            endPoint = task.startPoint + direction * length;
        }

        auto branch = std::make_shared<Branch>(
            task.startPoint, endPoint, task.diameter, task.generation);
        branch->isTerminal = true;
        branch->associatedVolume = task.region.volume;
        branch->associatedBounds = task.region.bounds;
        return branch;
    }

    double applyRule7a(const BranchTask& task, double initialRatio) const {
        Vector3D direction = task.direction.normalized();
        double distanceToBoundary = findDistanceToBoundary(task.startPoint, direction);
        double ratio = initialRatio;

        for (int i = 0; i < 20; ++i) {
            double length = task.diameter * ratio;
            double distToLengthRatio = distanceToBoundary / length;

            if (distToLengthRatio >= params_.distanceToLengthRatioMin &&
                distToLengthRatio <= params_.distanceToLengthRatioMax) break;

            if (distToLengthRatio < params_.distanceToLengthRatioMin) {
                ratio -= 0.25;
            } else {
                ratio += 0.25;
            }
            ratio = std::max(ratio, 1.0);
        }
        return ratio;
    }

    void addBifurcationTasks(std::priority_queue<BranchTask>& queue,
                             BranchPtr parent, double parentFlowRate,
                             const RegionInfo& parentRegion,
                             const Vector3D& parentPlaneNormal) {
        if (!parent) return;

        Vector3D parentDir = parent->direction();
        double rotationAngle = params_.rotationAngle;

        if (params_.randomizeRotationAngle) {
            rotationAngle += random_.normal(0.0, params_.rotationAngleSD);
        }

        auto [region1, region2, volumeRatio] = divideRegion(parentRegion, parentDir, parentPlaneNormal);

        if (params_.enableRule8a) {
            auto result = applyRule8a(parentFlowRate, volumeRatio, rotationAngle,
                                     parentRegion, parentDir, parentPlaneNormal);
            rotationAngle = std::get<0>(result);
            region1 = std::get<1>(result);
            region2 = std::get<2>(result);
            volumeRatio = std::get<3>(result);
        }

        // Use fixed flow ratio if enabled (for symmetric/Weibel-style trees)
        double r = params_.useFixedFlowRatio ? params_.flowDividingRatio : volumeRatio;
        if (r > 0.5) r = 1.0 - r;
        r = std::max(r, 0.01);

        auto [minorDiam, majorDiam] = params_.calculateDaughterDiameters(parent->diameter, r);
        auto [minorAngle, majorAngle] = params_.calculateBranchingAngles(r);

        if (params_.enableRule4a) {
            double angleDiff = std::abs(minorAngle - majorAngle);
            if (angleDiff >= params_.angleDifferenceThreshold) {
                auto [newRegion1, newRegion2, newVolumeRatio] =
                    applyRule4a(parentRegion, parentDir, minorAngle, majorAngle, parentPlaneNormal);
                double newR = newVolumeRatio;
                if (newR > 0.5) newR = 1.0 - newR;
                newR = std::max(newR, 0.01);
                std::tie(minorDiam, majorDiam) = params_.calculateDaughterDiameters(parent->diameter, newR);
                std::tie(minorAngle, majorAngle) = params_.calculateBranchingAngles(newR);
                region1 = newRegion1;
                region2 = newRegion2;
                r = newR;
            }
        }

        if (params_.enableRule6a) {
            minorAngle = applyRule6a(region1, parentDir, minorAngle);
            majorAngle = applyRule6a(region2, parentDir, majorAngle);
        }

        Vector3D newPlaneNormal = calculateNewPlaneNormal(parentDir, parentPlaneNormal, rotationAngle);
        auto [minorDir, majorDir] = calculateDaughterDirections(parentDir, minorAngle, majorAngle, newPlaneNormal);

        double minorFlow = parentFlowRate * r;
        double majorFlow = parentFlowRate * (1.0 - r);

        RegionInfo minorRegion = (region1.volume <= region2.volume) ? region1 : region2;
        RegionInfo majorRegion = (region1.volume > region2.volume) ? region1 : region2;

        BranchTask minorTask;
        minorTask.parent = parent;
        minorTask.startPoint = parent->distalPoint;
        minorTask.direction = minorDir;
        minorTask.diameter = minorDiam;
        minorTask.flowRate = minorFlow;
        minorTask.generation = parent->generation + 1;
        minorTask.region = minorRegion;
        minorTask.branchingPlaneNormal = newPlaneNormal;
        minorTask.isMajor = false;

        BranchTask majorTask;
        majorTask.parent = parent;
        majorTask.startPoint = parent->distalPoint;
        majorTask.direction = majorDir;
        majorTask.diameter = majorDiam;
        majorTask.flowRate = majorFlow;
        majorTask.generation = parent->generation + 1;
        majorTask.region = majorRegion;
        majorTask.branchingPlaneNormal = newPlaneNormal;
        majorTask.isMajor = true;

        queue.push(minorTask);
        queue.push(majorTask);
    }

    std::tuple<RegionInfo, RegionInfo, double> divideRegion(
        const RegionInfo& parentRegion, const Vector3D& parentDir,
        const Vector3D& planeNormal) const {

        Vector3D splitDir = safeCrossNormalized(parentDir, planeNormal, findPerpendicular(parentDir));
        auto [b1, b2] = lungVolume_.subdivideVolume(parentRegion.bounds, splitDir);

        double v1 = estimateVolumeInBounds(b1);
        double v2 = estimateVolumeInBounds(b2);
        double total = v1 + v2;

        if (total < 1e-10) {
            total = parentRegion.volume;
            v1 = v2 = total / 2.0;
        }

        double volumeRatio = std::min(v1, v2) / total;
        return {RegionInfo(b1, v1), RegionInfo(b2, v2), volumeRatio};
    }

    std::tuple<RegionInfo, RegionInfo, double> applyRule4a(
        const RegionInfo& parentRegion, const Vector3D& parentDir,
        double minorAngle, double majorAngle, const Vector3D& planeNormal) const {

        double bisectorAngle = (minorAngle + majorAngle) / 2.0;
        Matrix3x3 rotation = Matrix3x3::rotationAxis(planeNormal, bisectorAngle / 2.0);
        Vector3D adjustedDir = rotation * parentDir;
        Vector3D splitDir = safeCrossNormalized(adjustedDir, planeNormal, findPerpendicular(adjustedDir));

        auto [b1, b2] = lungVolume_.subdivideVolume(parentRegion.bounds, splitDir);

        double v1 = estimateVolumeInBounds(b1);
        double v2 = estimateVolumeInBounds(b2);
        double total = v1 + v2;
        if (total < 1e-10) total = parentRegion.volume;

        double volumeRatio = std::min(v1, v2) / total;
        return {RegionInfo(b1, v1), RegionInfo(b2, v2), volumeRatio};
    }

    double applyRule6a(const RegionInfo& region, const Vector3D& parentDir, double angle) const {
        Vector3D diff = region.centroid - region.bounds.center();
        if (diff.lengthSquared() < 1e-12) {
            // Centroid is at center, no adjustment needed
            return angle;
        }
        Vector3D toRegion = diff / diff.length();
        double dotProduct = parentDir.dot(toRegion);

        if (dotProduct < 0.5) {
            double volumeBisectingAngle = std::acos(std::clamp(dotProduct, -1.0, 1.0));
            if (angle < volumeBisectingAngle) {
                angle = (volumeBisectingAngle + angle) / 2.0;
                angle = std::min(angle, Constants::HALF_PI);
            }
        }
        return angle;
    }

    std::tuple<double, RegionInfo, RegionInfo, double> applyRule8a(
        double flowRate, double volumeRatio, double rotationAngle,
        const RegionInfo& region, const Vector3D& parentDir,
        const Vector3D& planeNormal) const {

        double threshold = params_.volumeDividingThreshold;
        if (flowRate < 1.5 * params_.flowThreshold) threshold = 0.35;

        if (volumeRatio >= threshold) {
            auto [r1, r2, vr] = divideRegion(region, parentDir, planeNormal);
            return {rotationAngle, r1, r2, vr};
        }

        double step = Constants::toRadians(9.0);
        double bestRatio = volumeRatio;
        double bestAngle = rotationAngle;
        RegionInfo bestR1, bestR2;

        for (int sign : {1, -1}) {
            for (int i = 1; i <= 10; ++i) {
                double testAngle = rotationAngle + sign * i * step;
                Vector3D testNormal = calculateNewPlaneNormal(parentDir, planeNormal, testAngle);
                auto [r1, r2, testRatio] = divideRegion(region, parentDir, testNormal);

                if (testRatio >= threshold) return {testAngle, r1, r2, testRatio};
                if (testRatio > bestRatio) {
                    bestRatio = testRatio;
                    bestAngle = testAngle;
                    bestR1 = r1;
                    bestR2 = r2;
                }
            }
        }
        return {bestAngle, bestR1, bestR2, bestRatio};
    }

    Vector3D calculateNewPlaneNormal(const Vector3D& parentDir,
                                     const Vector3D& oldPlaneNormal,
                                     double rotationAngle) const {
        Matrix3x3 rotation = Matrix3x3::rotationAxis(parentDir, rotationAngle);
        return safeNormalize(rotation * oldPlaneNormal, oldPlaneNormal);
    }

    std::pair<Vector3D, Vector3D> calculateDaughterDirections(
        const Vector3D& parentDir, double minorAngle, double majorAngle,
        const Vector3D& planeNormal) const {

        Matrix3x3 minorRotation = Matrix3x3::rotationAxis(planeNormal, minorAngle);
        Vector3D minorDir = minorRotation * parentDir;

        Matrix3x3 majorRotation = Matrix3x3::rotationAxis(planeNormal, -majorAngle);
        Vector3D majorDir = majorRotation * parentDir;

        return {safeNormalize(minorDir, parentDir), safeNormalize(majorDir, parentDir)};
    }

    Vector3D findPerpendicular(const Vector3D& v) const {
        if (std::abs(v.z) < 0.9) {
            return safeCrossNormalized(v, Vector3D::unitZ(), Vector3D::unitX());
        } else {
            return safeCrossNormalized(v, Vector3D::unitX(), Vector3D::unitY());
        }
    }

    double findMaxLengthInVolume(const Vector3D& start, const Vector3D& direction,
                                  double maxLength) const {
        double lo = 0.0, hi = maxLength;
        for (int i = 0; i < 20; ++i) {
            double mid = (lo + hi) / 2.0;
            Vector3D testPoint = start + direction * mid;
            if (lungVolume_.contains(testPoint)) lo = mid;
            else hi = mid;
        }
        return lo * 0.95;
    }

    double findDistanceToBoundary(const Vector3D& start, const Vector3D& direction) const {
        double lo = 0.0, hi = 100.0;
        while (hi < 1000.0 && lungVolume_.contains(start + direction * hi)) hi *= 2.0;
        for (int i = 0; i < 25; ++i) {
            double mid = (lo + hi) / 2.0;
            if (lungVolume_.contains(start + direction * mid)) lo = mid;
            else hi = mid;
        }
        return lo;
    }

    double estimateVolumeInBounds(const BoundingBox& bounds) const {
        const int samples = 8;
        int insideCount = 0;
        int totalCount = 0;

        Vector3D size = bounds.max() - bounds.min();
        Vector3D step = size / static_cast<double>(samples);

        for (int i = 0; i < samples; ++i) {
            for (int j = 0; j < samples; ++j) {
                for (int k = 0; k < samples; ++k) {
                    Vector3D point = bounds.min() + Vector3D(
                        (i + 0.5) * step.x, (j + 0.5) * step.y, (k + 0.5) * step.z);
                    if (lungVolume_.contains(point)) insideCount++;
                    totalCount++;
                }
            }
        }

        double fraction = static_cast<double>(insideCount) / static_cast<double>(totalCount);
        return bounds.volume() * fraction;
    }
};

} // namespace Kitaoka

#endif // KITAOKAGENERATOR_H
