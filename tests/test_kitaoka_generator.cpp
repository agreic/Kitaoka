/**
 * @file test_kitaoka_generator.cpp
 * @brief Unit tests for KitaokaGenerator class
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#include "TestFramework.h"
#include "KitaokaGenerator.h"
#include "AirwayTree.h"
#include "LungVolume.h"
#include <cmath>

using namespace Kitaoka;

// ==================== Basic Generation Tests ====================

TEST(KitaokaGenerator_GeneratesTree) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 5;
    params.minimumDiameter = 0.5;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    ASSERT_TRUE(tree != nullptr);
    ASSERT_FALSE(tree->empty());
}

TEST(KitaokaGenerator_HasRoot) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 3;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    ASSERT_TRUE(tree->getRoot() != nullptr);
}

TEST(KitaokaGenerator_RootIsTrachea) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 3;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    auto root = tree->getRoot();
    ASSERT_EQ(0, root->generation);
    ASSERT_NEAR(params.initialDiameter, root->diameter, 1e-6);
}

TEST(KitaokaGenerator_TreeHasBranches) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 5;
    params.minimumDiameter = 0.5;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    ASSERT_GT(tree->size(), 1u);  // More than just trachea
}

// ==================== Parameter Tests ====================

TEST(KitaokaGenerator_RespectsMaxGeneration) {
    KitaokaParameters params;
    params.maxGeneration = 5;
    params.minimumDiameter = 0.01;  // Very small to not limit by diameter
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& stats = tree->getStatistics();
    ASSERT_LE(stats.maxGeneration, params.maxGeneration);
}

TEST(KitaokaGenerator_RespectsMinDiameter) {
    KitaokaParameters params;
    params.maxGeneration = 30;  // High to not limit by generation
    params.minimumDiameter = 0.5;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& branches = tree->getAllBranches();
    for (const auto& branch : branches) {
        ASSERT_GE(branch->diameter, params.minimumDiameter);
    }
}

TEST(KitaokaGenerator_DifferentModesWork) {
    // Test default mode
    {
        KitaokaGenerator gen(KitaokaParameters::defaultHuman());
        (void)gen.getParameters();  // Just ensure it doesn't crash
    }
    
    // Test symmetric mode
    {
        KitaokaParameters params = KitaokaParameters::symmetric();
        params.maxGeneration = 3;
        KitaokaGenerator gen(params);
        auto tree = gen.generate();
        ASSERT_TRUE(tree != nullptr);
    }
    
    // Test fast mode
    {
        KitaokaGenerator gen(KitaokaParameters::fast());
        auto tree = gen.generate();
        ASSERT_TRUE(tree != nullptr);
    }
}

// ==================== Branching Structure Tests ====================

TEST(KitaokaGenerator_EachBranchHasAtMostTwoChildren) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 8;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& branches = tree->getAllBranches();
    for (const auto& branch : branches) {
        int childCount = 0;
        if (branch->majorChild) childCount++;
        if (branch->minorChild) childCount++;
        ASSERT_LE(childCount, 2);
    }
}

TEST(KitaokaGenerator_ChildrenConnectToParent) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 5;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& branches = tree->getAllBranches();
    for (const auto& branch : branches) {
        if (branch->generation > 0) {
            // Non-root branches should have a parent
            auto parent = branch->parent.lock();
            ASSERT_TRUE(parent != nullptr);
        }
    }
}

TEST(KitaokaGenerator_ChildStartsAtParentEnd) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 5;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& branches = tree->getAllBranches();
    for (const auto& branch : branches) {
        if (branch->majorChild) {
            Vector3D parentEnd = branch->distalPoint;
            Vector3D childStart = branch->majorChild->proximalPoint;
            ASSERT_TRUE(parentEnd.approxEquals(childStart, 1e-6));
        }
        if (branch->minorChild) {
            Vector3D parentEnd = branch->distalPoint;
            Vector3D childStart = branch->minorChild->proximalPoint;
            ASSERT_TRUE(parentEnd.approxEquals(childStart, 1e-6));
        }
    }
}

// ==================== Diameter Tests (Murray's Law) ====================

TEST(KitaokaGenerator_DiameterDecreases) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 8;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& branches = tree->getAllBranches();
    for (const auto& branch : branches) {
        if (branch->majorChild) {
            ASSERT_LT(branch->majorChild->diameter, branch->diameter);
        }
        if (branch->minorChild) {
            ASSERT_LT(branch->minorChild->diameter, branch->diameter);
        }
    }
}

TEST(KitaokaGenerator_MajorChildLargerThanMinor) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 8;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& branches = tree->getAllBranches();
    for (const auto& branch : branches) {
        if (branch->majorChild && branch->minorChild) {
            ASSERT_GE(branch->majorChild->diameter, branch->minorChild->diameter);
        }
    }
}

TEST(KitaokaGenerator_ApproximateMurrayLaw) {
    KitaokaParameters params;
    params.maxGeneration = 10;
    params.minimumDiameter = 0.1;
    params.useVolumeFilling = false;  // Disable for cleaner test
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& branches = tree->getAllBranches();
    for (const auto& branch : branches) {
        if (branch->majorChild && branch->minorChild) {
            double d_parent = branch->diameter;
            double d_major = branch->majorChild->diameter;
            double d_minor = branch->minorChild->diameter;
            
            // Murray's law with n=2.8: d^n = d₁^n + d₂^n
            double n = params.diameterExponent;
            double parentPow = std::pow(d_parent, n);
            double childrenPow = std::pow(d_major, n) + std::pow(d_minor, n);
            
            // Allow some tolerance due to algorithm implementation
            ASSERT_NEAR(parentPow, childrenPow, parentPow * 0.15);
        }
    }
}

// ==================== Generation Tests ====================

TEST(KitaokaGenerator_GenerationIncreases) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 8;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& branches = tree->getAllBranches();
    for (const auto& branch : branches) {
        if (branch->majorChild) {
            ASSERT_EQ(branch->generation + 1, branch->majorChild->generation);
        }
        if (branch->minorChild) {
            ASSERT_EQ(branch->generation + 1, branch->minorChild->generation);
        }
    }
}

TEST(KitaokaGenerator_StartsAtGeneration0) {
    KitaokaParameters params = KitaokaParameters::fast();
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    auto root = tree->getRoot();
    ASSERT_EQ(0, root->generation);
}

// ==================== Statistics Tests ====================

TEST(KitaokaGenerator_StatisticsAreValid) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 8;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& stats = tree->getStatistics();
    
    ASSERT_GT(stats.totalBranches, 0u);
    ASSERT_GT(stats.terminalBranches, 0u);
    ASSERT_GE(stats.maxGeneration, 0);
    ASSERT_GT(stats.totalVolume, 0.0);
    ASSERT_GT(stats.totalSurfaceArea, 0.0);
    ASSERT_GT(stats.totalLength, 0.0);
}

TEST(KitaokaGenerator_BranchCountMatchesStats) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 8;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& stats = tree->getStatistics();
    
    ASSERT_EQ(tree->size(), stats.totalBranches);
}

TEST(KitaokaGenerator_TerminalCountCorrect) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 8;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generate();
    
    const auto& stats = tree->getStatistics();
    
    size_t countedTerminals = 0;
    for (const auto& branch : tree->getAllBranches()) {
        if (!branch->hasChildren()) {
            countedTerminals++;
        }
    }
    
    ASSERT_EQ(countedTerminals, stats.terminalBranches);
}

// ==================== Reproducibility Tests ====================

TEST(KitaokaGenerator_SeedReproducibility) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 8;
    params.randomSeed = 12345;
    params.randomizeLengthRatio = true;
    params.randomizeRotationAngle = true;
    
    KitaokaGenerator gen1(params);
    auto tree1 = gen1.generate();
    
    KitaokaGenerator gen2(params);
    auto tree2 = gen2.generate();
    
    // Trees should have same structure
    ASSERT_EQ(tree1->size(), tree2->size());
}

// ==================== Lung Volume Tests ====================

TEST(KitaokaGenerator_WithLungVolume) {
    KitaokaParameters params = KitaokaParameters::fast();
    params.maxGeneration = 8;
    params.useVolumeFilling = true;
    
    LungVolume volume(LungVolume::Shape::ELLIPSOID);
    
    KitaokaGenerator generator(params);
    generator.setLungVolume(volume);
    
    auto tree = generator.generate();
    
    ASSERT_TRUE(tree != nullptr);
    ASSERT_GT(tree->size(), 1u);
}

// ==================== Symmetric Tree Tests ====================

TEST(KitaokaGenerator_SymmetricTreeGeneration) {
    KitaokaParameters params = KitaokaParameters::symmetric();
    params.maxGeneration = 5;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generateSymmetric();
    
    ASSERT_TRUE(tree != nullptr);
}

TEST(KitaokaGenerator_SymmetricTreeMoreBalanced) {
    KitaokaParameters params = KitaokaParameters::symmetric();
    params.maxGeneration = 6;
    params.minimumDiameter = 0.3;
    
    KitaokaGenerator generator(params);
    auto tree = generator.generateSymmetric();
    
    // In a symmetric tree, children should have similar diameters
    const auto& branches = tree->getAllBranches();
    for (const auto& branch : branches) {
        if (branch->majorChild && branch->minorChild) {
            double ratio = branch->minorChild->diameter / branch->majorChild->diameter;
            // Symmetric should have ratio close to 1
            ASSERT_GT(ratio, 0.8);
        }
    }
}
