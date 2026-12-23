#include "workshop.hpp"

namespace pcw {

const char* project_name() {
    return "Procedural Character Workshop";
}

const char* project_version() {
    return "0.8.0";
}

const char* current_stage() {
    return "Stage 7 - Inverse kinematics and weapon handling";
}

const char* current_stage_summary() {
    return "Two-bone IK, joint constraints, hand-pose application, and weapon grip solving. "
           "Later animation and interface stages have not started.";
}

}  // namespace pcw
