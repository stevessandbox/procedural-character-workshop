#include "workshop.hpp"

namespace pcw {

const char* project_name() {
    return "Procedural Character Workshop";
}

const char* project_version() {
    return "0.6.0";
}

const char* current_stage() {
    return "Stage 5 - Smooth skin deformation";
}

const char* current_stage_summary() {
    return "Connected deformable humanoid geometry, automatic vertex weights, CPU linear blend skinning, "
           "and skinned animation export. Inverse kinematics and later stages have not started.";
}

}  // namespace pcw
