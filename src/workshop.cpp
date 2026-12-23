#include "workshop.hpp"

namespace pcw {

const char* project_name() {
    return "Procedural Character Workshop";
}

const char* project_version() {
    return "0.5.0";
}

const char* current_stage() {
    return "Stage 4 - Animation foundation";
}

const char* current_stage_summary() {
    return "Reusable skeletal animation clips, playback, crossfade blending, and animated GLB export. "
           "Inverse kinematics and later stages have not started.";
}

}  // namespace pcw
