#include "workshop.hpp"

#include <iostream>

int main() {
    std::cout << pcw::project_name() << '\n'
              << "Version: " << pcw::project_version() << '\n'
              << "Stage: " << pcw::current_stage() << '\n'
              << pcw::current_stage_summary() << '\n';
    return 0;
}
