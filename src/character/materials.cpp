#include "character/materials.hpp"

#include <stdexcept>
#include <utility>

namespace pcw {

int MaterialLibrary::add(Material material) {
    const int existing = find(material.name);
    if (existing >= 0) {
        materials_[static_cast<std::size_t>(existing)] = std::move(material);
        return existing;
    }
    materials_.push_back(std::move(material));
    return static_cast<int>(materials_.size() - 1);
}

int MaterialLibrary::find(const std::string& name) const {
    for (std::size_t i = 0; i < materials_.size(); ++i) {
        if (materials_[i].name == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

const Material& MaterialLibrary::get(int index) const {
    if (index < 0 || index >= static_cast<int>(materials_.size())) {
        throw std::out_of_range("material index is out of range");
    }
    return materials_[static_cast<std::size_t>(index)];
}

Material make_surface_material(const std::string& name, Vec3 color, float metallic, float roughness) {
    Material material;
    material.name = name;
    material.base_color = color;
    material.metallic = metallic;
    material.roughness = roughness;
    return material;
}

MaterialLibrary make_default_material_library() {
    MaterialLibrary library;
    library.add(make_surface_material("skin", {0.82f, 0.68f, 0.56f}, 0.02f, 0.62f));
    library.add(make_surface_material("cloth", {0.36f, 0.28f, 0.22f}, 0.00f, 0.78f));
    library.add(make_surface_material("leather", {0.28f, 0.18f, 0.12f}, 0.04f, 0.58f));
    library.add(make_surface_material("metal", {0.62f, 0.64f, 0.68f}, 0.82f, 0.28f));
    library.add(make_surface_material("dark_metal", {0.22f, 0.23f, 0.25f}, 0.74f, 0.34f));
    return library;
}

MaterialLibrary make_workshop_material_library() {
    MaterialLibrary library = make_default_material_library();
    library.add(make_surface_material("hair", {0.08f, 0.06f, 0.05f}, 0.00f, 0.82f));
    library.add(make_surface_material("cloth_dark", {0.07f, 0.07f, 0.08f}, 0.00f, 0.86f));
    library.add(make_surface_material("leather_dark", {0.10f, 0.08f, 0.07f}, 0.04f, 0.62f));
    library.add(make_surface_material("steel_blackened", {0.12f, 0.12f, 0.13f}, 0.80f, 0.46f));
    library.add(make_surface_material("gold_worn", {0.62f, 0.48f, 0.22f}, 0.88f, 0.36f));
    library.add(make_surface_material("steel_weathered", {0.38f, 0.39f, 0.41f}, 0.78f, 0.40f));
    library.add(make_surface_material("beard", {0.10f, 0.07f, 0.05f}, 0.00f, 0.84f));
    return library;
}

}  // namespace pcw
