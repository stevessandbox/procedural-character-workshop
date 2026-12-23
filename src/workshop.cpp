#include "workshop.hpp"

namespace pcw {

const char* project_name() {
    return "Procedural Character Workshop";
}

const char* project_version() {
    return "0.4.0";
}

const char* current_stage() {
    return "Stage 3 - Skeleton and bind pose";
}

const char* current_stage_summary() {
    return "Reusable skeleton, humanoid bind pose, rigid mesh association, and skinned GLB export. "
           "Animation playback, inverse kinematics, and later stages have not started.";
}

}  // namespace pcw
