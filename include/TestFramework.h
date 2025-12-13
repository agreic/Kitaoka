/**
 * @file TestFramework.h
 * @brief Simple unit testing framework (header-only)
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#ifndef TESTFRAMEWORK_H
#define TESTFRAMEWORK_H

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <sstream>
#include <cmath>
#include <chrono>

namespace Kitaoka {
namespace Test {

// Test result
struct TestResult {
    std::string name;
    bool passed;
    std::string message;
    double durationMs;
};

// Test case
struct TestCase {
    std::string name;
    std::function<void()> function;
};

// Global test registry
class TestRegistry {
private:
    std::vector<TestCase> tests_;
    std::vector<TestResult> results_;
    std::string currentTestName_;
    bool currentTestPassed_;
    std::string currentTestMessage_;
    
    TestRegistry() = default;

public:
    static TestRegistry& instance() {
        static TestRegistry registry;
        return registry;
    }

    void registerTest(const std::string& name, std::function<void()> func) {
        tests_.push_back({name, func});
    }

    void setCurrentTest(const std::string& name) {
        currentTestName_ = name;
        currentTestPassed_ = true;
        currentTestMessage_.clear();
    }

    void failCurrentTest(const std::string& message) {
        currentTestPassed_ = false;
        if (!currentTestMessage_.empty()) {
            currentTestMessage_ += "\n";
        }
        currentTestMessage_ += message;
    }

    bool runAll() {
        results_.clear();
        int passed = 0;
        int failed = 0;

        std::cout << "\n========================================\n";
        std::cout << "       Running Kitaoka Tests\n";
        std::cout << "========================================\n\n";

        for (const auto& test : tests_) {
            setCurrentTest(test.name);
            
            auto start = std::chrono::high_resolution_clock::now();
            
            try {
                test.function();
            } catch (const std::exception& e) {
                failCurrentTest(std::string("Exception: ") + e.what());
            } catch (...) {
                failCurrentTest("Unknown exception");
            }
            
            auto end = std::chrono::high_resolution_clock::now();
            double durationMs = std::chrono::duration<double, std::milli>(end - start).count();

            TestResult result{currentTestName_, currentTestPassed_, currentTestMessage_, durationMs};
            results_.push_back(result);

            if (currentTestPassed_) {
                std::cout << "  [PASS] " << test.name << " (" << durationMs << " ms)\n";
                passed++;
            } else {
                std::cout << "  [FAIL] " << test.name << " (" << durationMs << " ms)\n";
                std::cout << "         " << currentTestMessage_ << "\n";
                failed++;
            }
        }

        std::cout << "\n----------------------------------------\n";
        std::cout << "Results: " << passed << " passed, " << failed << " failed, " 
                  << tests_.size() << " total\n";
        std::cout << "========================================\n\n";

        return failed == 0;
    }

    const std::vector<TestResult>& getResults() const { return results_; }
};

// Macros for test definition
#define TEST(name) \
    void test_##name(); \
    namespace { \
        struct TestRegistrar_##name { \
            TestRegistrar_##name() { \
                Kitaoka::Test::TestRegistry::instance().registerTest(#name, test_##name); \
            } \
        } testRegistrarInstance_##name; \
    } \
    void test_##name()

// Assertion macros
#define ASSERT_TRUE(condition) \
    do { \
        if (!(condition)) { \
            std::ostringstream oss; \
            oss << "ASSERT_TRUE failed: " << #condition << " at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
    } while(0)

#define ASSERT_FALSE(condition) \
    do { \
        if (condition) { \
            std::ostringstream oss; \
            oss << "ASSERT_FALSE failed: " << #condition << " at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
    } while(0)

#define ASSERT_EQ(expected, actual) \
    do { \
        if ((expected) != (actual)) { \
            std::ostringstream oss; \
            oss << "ASSERT_EQ failed: expected " << (expected) << ", got " << (actual) \
                << " at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
    } while(0)

#define ASSERT_NE(val1, val2) \
    do { \
        if ((val1) == (val2)) { \
            std::ostringstream oss; \
            oss << "ASSERT_NE failed: both values equal " << (val1) \
                << " at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
    } while(0)

#define ASSERT_NEAR(expected, actual, tolerance) \
    do { \
        if (std::abs((expected) - (actual)) > (tolerance)) { \
            std::ostringstream oss; \
            oss << "ASSERT_NEAR failed: expected " << (expected) << " ± " << (tolerance) \
                << ", got " << (actual) << " at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
    } while(0)

#define ASSERT_GT(val1, val2) \
    do { \
        if (!((val1) > (val2))) { \
            std::ostringstream oss; \
            oss << "ASSERT_GT failed: " << (val1) << " <= " << (val2) \
                << " at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
    } while(0)

#define ASSERT_GE(val1, val2) \
    do { \
        if (!((val1) >= (val2))) { \
            std::ostringstream oss; \
            oss << "ASSERT_GE failed: " << (val1) << " < " << (val2) \
                << " at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
    } while(0)

#define ASSERT_LT(val1, val2) \
    do { \
        if (!((val1) < (val2))) { \
            std::ostringstream oss; \
            oss << "ASSERT_LT failed: " << (val1) << " >= " << (val2) \
                << " at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
    } while(0)

#define ASSERT_LE(val1, val2) \
    do { \
        if (!((val1) <= (val2))) { \
            std::ostringstream oss; \
            oss << "ASSERT_LE failed: " << (val1) << " > " << (val2) \
                << " at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
    } while(0)

#define ASSERT_THROWS(expr, exceptionType) \
    do { \
        bool caught = false; \
        try { \
            expr; \
        } catch (const exceptionType&) { \
            caught = true; \
        } catch (...) { \
            std::ostringstream oss; \
            oss << "ASSERT_THROWS failed: wrong exception type at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
        if (!caught) { \
            std::ostringstream oss; \
            oss << "ASSERT_THROWS failed: no exception thrown at " << __FILE__ << ":" << __LINE__; \
            Kitaoka::Test::TestRegistry::instance().failCurrentTest(oss.str()); \
            return; \
        } \
    } while(0)

#define RUN_ALL_TESTS() Kitaoka::Test::TestRegistry::instance().runAll()

} // namespace Test
} // namespace Kitaoka

#endif // TESTFRAMEWORK_H
