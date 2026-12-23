#pragma once

#include "geometry/material.hpp"

#include <string>
#include <vector>

namespace pcw {

// Reusable metallic-roughness definitions. Textures remain a later capability.
class MaterialLibrary {
public:
    int add(Material material);
    int find(const std::string& name) const;
    const Material& get(int index) const;
    const std::vector<Material>& materials() const { return materials_; }

private:
    std::vector<Material> materials_;
};

Material make_surface_material(const std::string& name, Vec3 color, float metallic, float roughness);
MaterialLibrary make_default_material_library();

// Default library plus worn steel, muted gold, dark cloth, dark leather, hair,
// beard, and weathered steel for exposed structural details.
MaterialLibrary make_workshop_material_library();

}  // namespace pcw
