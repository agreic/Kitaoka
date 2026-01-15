/**
 * @file test_main.cpp
 * @brief Test runner for all Kitaoka model tests
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#include "TestFramework.h"
#include <iostream>

// Include all test files
#include "test_vector3d.cpp"
#include "test_matrix3x3.cpp"
#include "test_branch.cpp"
#include "test_lung_volume.cpp"
#include "test_kitaoka_generator.cpp"
#include "test_volume_grid.cpp"
#include "test_rule_system.cpp"

int main(int /*argc*/, char** /*argv*/) {
    std::cout << "\n";
    std::cout << "================================================\n";
    std::cout << "  Kitaoka Airway Tree Model - Test Suite\n";
    std::cout << "  Implementation of Kitaoka et al. (1999)\n";
    std::cout << "================================================\n";
    
    bool allPassed = RUN_ALL_TESTS();
    
    return allPassed ? 0 : 1;
}
