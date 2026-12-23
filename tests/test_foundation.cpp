#include "workshop.hpp"

#include <cstring>
#include <iostream>

namespace {

int g_failures = 0;

void expect_true(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++g_failures;
    } else {
        std::cout << "PASS: " << message << '\n';
    }
}

void expect_streq(const char* actual, const char* expected, const char* message) {
    const bool match = actual != nullptr && expected != nullptr && std::strcmp(actual, expected) == 0;
    if (!match) {
        std::cerr << "FAIL: " << message << " (got '"
                  << (actual ? actual : "<null>") << "', expected '"
                  << (expected ? expected : "<null>") << "')\n";
        ++g_failures;
    } else {
        std::cout << "PASS: " << message << '\n';
    }
}

}  // namespace

int main() {
    expect_streq(pcw::project_name(), "Procedural Character Workshop", "project name");
    expect_streq(pcw::project_version(), "0.9.8", "project version");
    expect_streq(pcw::current_stage(), "Stage 9B.9 - Solace Justiciar armour and equipment shape refinement",
                 "current stage");
    expect_true(pcw::current_stage_summary() != nullptr && pcw::current_stage_summary()[0] != '\0',
                "stage summary is present");

    if (g_failures != 0) {
        std::cerr << g_failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "All foundation tests passed\n";
    return 0;
}
