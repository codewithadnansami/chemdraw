#pragma once

#include <iostream>
#include <string>
#include <cstdlib>
#include <cmath>
#include <QString>

namespace MolForge {

inline std::string testMsgToString(const char *msg) { return std::string(msg); }
inline std::string testMsgToString(const std::string &msg) { return msg; }
inline std::string testMsgToString(const QString &msg) { return msg.toStdString(); }

class TestFailureException : public std::exception {
public:
    explicit TestFailureException(const std::string &msg) : m_msg(msg) {}
    const char* what() const noexcept override { return m_msg.c_str(); }
private:
    std::string m_msg;
};

inline int g_testAssertionsPassed = 0;
inline int g_testAssertionsFailed = 0;

#define TEST_CHECK(cond, message) \
    do { \
        if (!(cond)) { \
            std::string msgStr = ::MolForge::testMsgToString(message); \
            std::cerr << "    [ASSERTION FAILED] " << msgStr << "\n" \
                      << "      at " << __FILE__ << ":" << __LINE__ << " in " << __func__ << "\n" \
                      << "      Expression: " << #cond << "\n"; \
            g_testAssertionsFailed++; \
            throw TestFailureException(std::string("Assertion failed: ") + #cond + " (" + msgStr + ")"); \
        } else { \
            g_testAssertionsPassed++; \
        } \
    } while (0)

#define TEST_VERIFY(cond) TEST_CHECK(cond, #cond)

#define TEST_COMPARE_DOUBLE(actual, expected, tol, message) \
    do { \
        double diff_val = std::abs(static_cast<double>(actual) - static_cast<double>(expected)); \
        if (diff_val > (tol)) { \
            std::string msgStr = ::MolForge::testMsgToString(message); \
            std::cerr << "    [ASSERTION FAILED] " << msgStr << "\n" \
                      << "      at " << __FILE__ << ":" << __LINE__ << " in " << __func__ << "\n" \
                      << "      Actual: " << (actual) << ", Expected: " << (expected) \
                      << ", Difference: " << diff_val << " (Tolerance: " << (tol) << ")\n"; \
            g_testAssertionsFailed++; \
            throw TestFailureException(std::string("Double comparison failed: ") + msgStr); \
        } else { \
            g_testAssertionsPassed++; \
        } \
    } while (0)

#define TEST_COMPARE_EQ(actual, expected, message) \
    do { \
        if ((actual) != (expected)) { \
            std::string msgStr = ::MolForge::testMsgToString(message); \
            std::cerr << "    [ASSERTION FAILED] " << msgStr << "\n" \
                      << "      at " << __FILE__ << ":" << __LINE__ << " in " << __func__ << "\n" \
                      << "      Values are not equal!\n"; \
            g_testAssertionsFailed++; \
            throw TestFailureException(std::string("Equality failed: ") + msgStr); \
        } else { \
            g_testAssertionsPassed++; \
        } \
    } while (0)

} // namespace MolForge
