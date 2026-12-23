#include "workshop.hpp"

namespace pcw {

const char* project_name() {
    return "Procedural Character Workshop";
}

const char* project_version() {
    return "0.2.0";
}

const char* current_stage() {
    return "Stage 1 - Geometry foundation";
}

const char* current_stage_summary() {
    return "Mesh core, primitive generators, validation, and GLB export. "
           "Humanoid construction and later stages have not started.";
}

}  // namespace pcw
