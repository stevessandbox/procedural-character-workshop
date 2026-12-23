#include "export/glb.hpp"

#include "animation/animation.hpp"
#include "geometry/validate.hpp"

#include <cgltf_write.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace pcw {
namespace {

struct BufferWriter {
    std::vector<std::uint8_t> bytes;

    std::size_t append_aligned(const void* data, std::size_t size) {
        while (bytes.size() % 4 != 0) {
            bytes.push_back(0);
        }
        const std::size_t offset = bytes.size();
        const auto* begin = static_cast<const std::uint8_t*>(data);
        bytes.insert(bytes.end(), begin, begin + size);
        return offset;
    }
};

char* duplicate_string(const std::string& value) {
    char* copy = new char[value.size() + 1];
    std::memcpy(copy, value.c_str(), value.size() + 1);
    return copy;
}

void compute_position_bounds(const Mesh& mesh, float min_out[3], float max_out[3]) {
    min_out[0] = max_out[0] = mesh.vertices[0].position.x;
    min_out[1] = max_out[1] = mesh.vertices[0].position.y;
    min_out[2] = max_out[2] = mesh.vertices[0].position.z;
    for (const Vertex& vertex : mesh.vertices) {
        min_out[0] = vertex.position.x < min_out[0] ? vertex.position.x : min_out[0];
        min_out[1] = vertex.position.y < min_out[1] ? vertex.position.y : min_out[1];
        min_out[2] = vertex.position.z < min_out[2] ? vertex.position.z : min_out[2];
        max_out[0] = vertex.position.x > max_out[0] ? vertex.position.x : max_out[0];
        max_out[1] = vertex.position.y > max_out[1] ? vertex.position.y : max_out[1];
        max_out[2] = vertex.position.z > max_out[2] ? vertex.position.z : max_out[2];
    }
}

}  // namespace

ExportResult write_skinned_glb(const SkinnedModel& skinned, const std::vector<AnimationClip>& clips,
                               const std::string& path) {
    const ValidationReport report = validate_model(skinned.model);
    if (!report.ok()) {
        return {false, "refusing to export invalid model: " + report.summary()};
    }
    try {
        validate_skinned_model(skinned);
        for (const AnimationClip& clip : clips) {
            validate_clip(clip, skinned.skeleton);
        }
    } catch (const SkeletonError& error) {
        return {false, std::string("refusing to export invalid skeleton: ") + error.what()};
    } catch (const AnimationError& error) {
        return {false, std::string("refusing to export invalid animation: ") + error.what()};
    }
    if (path.empty()) {
        return {false, "export path is empty"};
    }

    BufferWriter writer;
    const std::size_t mesh_count = skinned.model.meshes.size();
    const std::size_t bone_count = skinned.skeleton.bones.size();
    const std::size_t views_per_mesh = 6;
    const std::size_t accessors_per_mesh = 6;
    std::size_t animation_sampler_count = 0;
    for (const AnimationClip& clip : clips) {
        animation_sampler_count += clip.channels.size();
    }
    const std::size_t view_count = mesh_count * views_per_mesh + 1 + animation_sampler_count * 2;
    const std::size_t accessor_count = mesh_count * accessors_per_mesh + 1 + animation_sampler_count * 2;

    std::vector<cgltf_buffer> buffers(1);
    std::vector<cgltf_buffer_view> views(view_count);
    std::vector<cgltf_accessor> accessors(accessor_count);
    std::vector<cgltf_material> materials(skinned.model.materials.size());
    std::vector<cgltf_mesh> meshes(mesh_count);
    std::vector<cgltf_primitive> primitives(mesh_count);
    std::vector<cgltf_attribute> attributes(mesh_count * 5);
    std::vector<cgltf_node> nodes(bone_count + mesh_count);
    std::vector<std::vector<cgltf_node*>> bone_children(bone_count);
    std::vector<cgltf_node*> joint_nodes(bone_count);
    std::vector<cgltf_node*> scene_nodes;
    std::vector<cgltf_scene> scenes(1);
    std::vector<cgltf_skin> skins(1);
    std::vector<cgltf_animation> animations(clips.size());
    std::vector<std::vector<cgltf_animation_sampler>> animation_samplers(clips.size());
    std::vector<std::vector<cgltf_animation_channel>> animation_channels(clips.size());
    std::vector<std::vector<float>> animation_times;
    std::vector<std::vector<float>> animation_values;
    std::vector<char*> owned_strings;

    auto own = [&](const std::string& value) {
        char* copy = duplicate_string(value);
        owned_strings.push_back(copy);
        return copy;
    };

    for (std::size_t i = 0; i < skinned.model.materials.size(); ++i) {
        const Material& src = skinned.model.materials[i];
        cgltf_material& dst = materials[i];
        std::memset(&dst, 0, sizeof(dst));
        dst.name = own(src.name.empty() ? "material_" + std::to_string(i) : src.name);
        dst.has_pbr_metallic_roughness = 1;
        dst.pbr_metallic_roughness.base_color_factor[0] = src.base_color.x;
        dst.pbr_metallic_roughness.base_color_factor[1] = src.base_color.y;
        dst.pbr_metallic_roughness.base_color_factor[2] = src.base_color.z;
        dst.pbr_metallic_roughness.base_color_factor[3] = src.alpha;
        dst.pbr_metallic_roughness.metallic_factor = src.metallic;
        dst.pbr_metallic_roughness.roughness_factor = src.roughness;
        dst.alpha_mode = src.alpha < 1.0f ? cgltf_alpha_mode_blend : cgltf_alpha_mode_opaque;
    }

    for (std::size_t bone_index = 0; bone_index < bone_count; ++bone_index) {
        const Bone& bone = skinned.skeleton.bones[bone_index];
        cgltf_node& node = nodes[bone_index];
        std::memset(&node, 0, sizeof(node));
        node.name = own(bone.name);
        node.has_translation = 1;
        node.translation[0] = bone.local.translation.x;
        node.translation[1] = bone.local.translation.y;
        node.translation[2] = bone.local.translation.z;
        node.has_rotation = 1;
        node.rotation[0] = bone.local.rotation.x;
        node.rotation[1] = bone.local.rotation.y;
        node.rotation[2] = bone.local.rotation.z;
        node.rotation[3] = bone.local.rotation.w;
        node.has_scale = 1;
        node.scale[0] = bone.local.scale.x;
        node.scale[1] = bone.local.scale.y;
        node.scale[2] = bone.local.scale.z;
        if (bone.parent >= 0) {
            bone_children[static_cast<std::size_t>(bone.parent)].push_back(&node);
        } else {
            scene_nodes.push_back(&node);
        }
        joint_nodes[bone_index] = &node;
    }
    for (std::size_t bone_index = 0; bone_index < bone_count; ++bone_index) {
        nodes[bone_index].children = bone_children[bone_index].data();
        nodes[bone_index].children_count = bone_children[bone_index].size();
    }

    std::vector<float> inverse_bind;
    inverse_bind.reserve(bone_count * 16);
    for (const Bone& bone : skinned.skeleton.bones) {
        inverse_bind.insert(inverse_bind.end(), bone.inverse_bind.m, bone.inverse_bind.m + 16);
    }
    const std::size_t ibm_view = mesh_count * views_per_mesh;
    const std::size_t ibm_accessor = mesh_count * accessors_per_mesh;
    const std::size_t ibm_offset =
        writer.append_aligned(inverse_bind.data(), inverse_bind.size() * sizeof(float));
    views[ibm_view] = {};
    views[ibm_view].buffer = &buffers[0];
    views[ibm_view].offset = ibm_offset;
    views[ibm_view].size = inverse_bind.size() * sizeof(float);
    accessors[ibm_accessor] = {};
    accessors[ibm_accessor].component_type = cgltf_component_type_r_32f;
    accessors[ibm_accessor].type = cgltf_type_mat4;
    accessors[ibm_accessor].count = bone_count;
    accessors[ibm_accessor].buffer_view = &views[ibm_view];

    skins[0] = {};
    skins[0].name = own(skinned.skeleton.name.empty() ? "skin" : skinned.skeleton.name);
    skins[0].joints = joint_nodes.data();
    skins[0].joints_count = joint_nodes.size();
    skins[0].skeleton = joint_nodes.empty() ? nullptr : joint_nodes[0];
    skins[0].inverse_bind_matrices = &accessors[ibm_accessor];

    for (std::size_t mesh_index = 0; mesh_index < mesh_count; ++mesh_index) {
        const Mesh& mesh = skinned.model.meshes[mesh_index];
        const MeshSkin& skin = skinned.skins[mesh_index];
        std::vector<float> positions;
        std::vector<float> normals;
        std::vector<float> uvs;
        std::vector<std::uint16_t> joints;
        std::vector<float> weights;
        positions.reserve(mesh.vertices.size() * 3);
        normals.reserve(mesh.vertices.size() * 3);
        uvs.reserve(mesh.vertices.size() * 2);
        joints.reserve(mesh.vertices.size() * 4);
        weights.reserve(mesh.vertices.size() * 4);
        for (std::size_t vertex_index = 0; vertex_index < mesh.vertices.size(); ++vertex_index) {
            const Vertex& vertex = mesh.vertices[vertex_index];
            const SkinInfluence& influence = skin.vertices[vertex_index];
            positions.push_back(vertex.position.x);
            positions.push_back(vertex.position.y);
            positions.push_back(vertex.position.z);
            normals.push_back(vertex.normal.x);
            normals.push_back(vertex.normal.y);
            normals.push_back(vertex.normal.z);
            uvs.push_back(vertex.uv.x);
            uvs.push_back(1.0f - vertex.uv.y);
            for (int i = 0; i < 4; ++i) {
                joints.push_back(influence.joints[i]);
                weights.push_back(influence.weights[i]);
            }
        }

        const std::size_t view_base = mesh_index * views_per_mesh;
        const std::size_t accessor_base = mesh_index * accessors_per_mesh;
        const std::size_t position_offset =
            writer.append_aligned(positions.data(), positions.size() * sizeof(float));
        const std::size_t normal_offset =
            writer.append_aligned(normals.data(), normals.size() * sizeof(float));
        const std::size_t uv_offset = writer.append_aligned(uvs.data(), uvs.size() * sizeof(float));
        const std::size_t joint_offset =
            writer.append_aligned(joints.data(), joints.size() * sizeof(std::uint16_t));
        const std::size_t weight_offset =
            writer.append_aligned(weights.data(), weights.size() * sizeof(float));
        const std::size_t index_offset =
            writer.append_aligned(mesh.indices.data(), mesh.indices.size() * sizeof(std::uint32_t));

        views[view_base + 0] = {};
        views[view_base + 0].buffer = &buffers[0];
        views[view_base + 0].offset = position_offset;
        views[view_base + 0].size = positions.size() * sizeof(float);
        views[view_base + 0].stride = 12;
        views[view_base + 0].type = cgltf_buffer_view_type_vertices;

        views[view_base + 1] = {};
        views[view_base + 1].buffer = &buffers[0];
        views[view_base + 1].offset = normal_offset;
        views[view_base + 1].size = normals.size() * sizeof(float);
        views[view_base + 1].stride = 12;
        views[view_base + 1].type = cgltf_buffer_view_type_vertices;

        views[view_base + 2] = {};
        views[view_base + 2].buffer = &buffers[0];
        views[view_base + 2].offset = uv_offset;
        views[view_base + 2].size = uvs.size() * sizeof(float);
        views[view_base + 2].stride = 8;
        views[view_base + 2].type = cgltf_buffer_view_type_vertices;

        views[view_base + 3] = {};
        views[view_base + 3].buffer = &buffers[0];
        views[view_base + 3].offset = joint_offset;
        views[view_base + 3].size = joints.size() * sizeof(std::uint16_t);
        views[view_base + 3].stride = 8;
        views[view_base + 3].type = cgltf_buffer_view_type_vertices;

        views[view_base + 4] = {};
        views[view_base + 4].buffer = &buffers[0];
        views[view_base + 4].offset = weight_offset;
        views[view_base + 4].size = weights.size() * sizeof(float);
        views[view_base + 4].stride = 16;
        views[view_base + 4].type = cgltf_buffer_view_type_vertices;

        views[view_base + 5] = {};
        views[view_base + 5].buffer = &buffers[0];
        views[view_base + 5].offset = index_offset;
        views[view_base + 5].size = mesh.indices.size() * sizeof(std::uint32_t);
        views[view_base + 5].type = cgltf_buffer_view_type_indices;

        accessors[accessor_base + 0] = {};
        accessors[accessor_base + 0].component_type = cgltf_component_type_r_32f;
        accessors[accessor_base + 0].type = cgltf_type_vec3;
        accessors[accessor_base + 0].count = mesh.vertices.size();
        accessors[accessor_base + 0].buffer_view = &views[view_base + 0];
        accessors[accessor_base + 0].has_min = 1;
        accessors[accessor_base + 0].has_max = 1;
        compute_position_bounds(mesh, accessors[accessor_base + 0].min, accessors[accessor_base + 0].max);

        accessors[accessor_base + 1] = {};
        accessors[accessor_base + 1].component_type = cgltf_component_type_r_32f;
        accessors[accessor_base + 1].type = cgltf_type_vec3;
        accessors[accessor_base + 1].count = mesh.vertices.size();
        accessors[accessor_base + 1].buffer_view = &views[view_base + 1];

        accessors[accessor_base + 2] = {};
        accessors[accessor_base + 2].component_type = cgltf_component_type_r_32f;
        accessors[accessor_base + 2].type = cgltf_type_vec2;
        accessors[accessor_base + 2].count = mesh.vertices.size();
        accessors[accessor_base + 2].buffer_view = &views[view_base + 2];

        accessors[accessor_base + 3] = {};
        accessors[accessor_base + 3].component_type = cgltf_component_type_r_16u;
        accessors[accessor_base + 3].type = cgltf_type_vec4;
        accessors[accessor_base + 3].count = mesh.vertices.size();
        accessors[accessor_base + 3].buffer_view = &views[view_base + 3];

        accessors[accessor_base + 4] = {};
        accessors[accessor_base + 4].component_type = cgltf_component_type_r_32f;
        accessors[accessor_base + 4].type = cgltf_type_vec4;
        accessors[accessor_base + 4].count = mesh.vertices.size();
        accessors[accessor_base + 4].buffer_view = &views[view_base + 4];

        accessors[accessor_base + 5] = {};
        accessors[accessor_base + 5].component_type = cgltf_component_type_r_32u;
        accessors[accessor_base + 5].type = cgltf_type_scalar;
        accessors[accessor_base + 5].count = mesh.indices.size();
        accessors[accessor_base + 5].buffer_view = &views[view_base + 5];

        cgltf_attribute* mesh_attributes = &attributes[mesh_index * 5];
        mesh_attributes[0] = {};
        mesh_attributes[0].name = own("POSITION");
        mesh_attributes[0].type = cgltf_attribute_type_position;
        mesh_attributes[0].data = &accessors[accessor_base + 0];
        mesh_attributes[1] = {};
        mesh_attributes[1].name = own("NORMAL");
        mesh_attributes[1].type = cgltf_attribute_type_normal;
        mesh_attributes[1].data = &accessors[accessor_base + 1];
        mesh_attributes[2] = {};
        mesh_attributes[2].name = own("TEXCOORD_0");
        mesh_attributes[2].type = cgltf_attribute_type_texcoord;
        mesh_attributes[2].data = &accessors[accessor_base + 2];
        mesh_attributes[3] = {};
        mesh_attributes[3].name = own("JOINTS_0");
        mesh_attributes[3].type = cgltf_attribute_type_joints;
        mesh_attributes[3].data = &accessors[accessor_base + 3];
        mesh_attributes[4] = {};
        mesh_attributes[4].name = own("WEIGHTS_0");
        mesh_attributes[4].type = cgltf_attribute_type_weights;
        mesh_attributes[4].data = &accessors[accessor_base + 4];

        primitives[mesh_index] = {};
        primitives[mesh_index].type = cgltf_primitive_type_triangles;
        primitives[mesh_index].indices = &accessors[accessor_base + 5];
        primitives[mesh_index].material = &materials[mesh.material_index];
        primitives[mesh_index].attributes = mesh_attributes;
        primitives[mesh_index].attributes_count = 5;

        meshes[mesh_index] = {};
        meshes[mesh_index].name = own(mesh.name.empty() ? "mesh_" + std::to_string(mesh_index) : mesh.name);
        meshes[mesh_index].primitives = &primitives[mesh_index];
        meshes[mesh_index].primitives_count = 1;

        cgltf_node& mesh_node = nodes[bone_count + mesh_index];
        std::memset(&mesh_node, 0, sizeof(mesh_node));
        mesh_node.name = meshes[mesh_index].name;
        mesh_node.mesh = &meshes[mesh_index];
        mesh_node.skin = &skins[0];
        scene_nodes.push_back(&mesh_node);
    }

    std::size_t animation_resource = 0;
    for (std::size_t clip_index = 0; clip_index < clips.size(); ++clip_index) {
        const AnimationClip& clip = clips[clip_index];
        animation_samplers[clip_index].resize(clip.channels.size());
        animation_channels[clip_index].resize(clip.channels.size());
        for (std::size_t channel_index = 0; channel_index < clip.channels.size(); ++channel_index) {
            const AnimationChannel& channel = clip.channels[channel_index];
            std::vector<float> times;
            std::vector<float> values;
            cgltf_type output_type = cgltf_type_vec3;
            cgltf_animation_path_type path_type = cgltf_animation_path_type_translation;
            if (channel.path == ChannelPath::Rotation) {
                path_type = cgltf_animation_path_type_rotation;
                output_type = cgltf_type_vec4;
                times.reserve(channel.rotation_keys.size());
                values.reserve(channel.rotation_keys.size() * 4);
                for (const QuatKey& key : channel.rotation_keys) {
                    const Quat rotation = quat_normalize(key.value);
                    times.push_back(key.time);
                    values.push_back(rotation.x);
                    values.push_back(rotation.y);
                    values.push_back(rotation.z);
                    values.push_back(rotation.w);
                }
            } else {
                path_type = channel.path == ChannelPath::Scale ? cgltf_animation_path_type_scale
                                                              : cgltf_animation_path_type_translation;
                times.reserve(channel.vec3_keys.size());
                values.reserve(channel.vec3_keys.size() * 3);
                for (const Vec3Key& key : channel.vec3_keys) {
                    times.push_back(key.time);
                    values.push_back(key.value.x);
                    values.push_back(key.value.y);
                    values.push_back(key.value.z);
                }
            }

            animation_times.push_back(std::move(times));
            animation_values.push_back(std::move(values));
            const std::vector<float>& stored_times = animation_times.back();
            const std::vector<float>& stored_values = animation_values.back();

            const std::size_t time_view = mesh_count * views_per_mesh + 1 + animation_resource * 2;
            const std::size_t value_view = time_view + 1;
            const std::size_t time_accessor = mesh_count * accessors_per_mesh + 1 + animation_resource * 2;
            const std::size_t value_accessor = time_accessor + 1;
            const std::size_t time_offset =
                writer.append_aligned(stored_times.data(), stored_times.size() * sizeof(float));
            const std::size_t value_offset =
                writer.append_aligned(stored_values.data(), stored_values.size() * sizeof(float));

            views[time_view] = {};
            views[time_view].buffer = &buffers[0];
            views[time_view].offset = time_offset;
            views[time_view].size = stored_times.size() * sizeof(float);

            views[value_view] = {};
            views[value_view].buffer = &buffers[0];
            views[value_view].offset = value_offset;
            views[value_view].size = stored_values.size() * sizeof(float);

            accessors[time_accessor] = {};
            accessors[time_accessor].component_type = cgltf_component_type_r_32f;
            accessors[time_accessor].type = cgltf_type_scalar;
            accessors[time_accessor].count = stored_times.size();
            accessors[time_accessor].buffer_view = &views[time_view];
            accessors[time_accessor].has_min = 1;
            accessors[time_accessor].has_max = 1;
            accessors[time_accessor].min[0] = stored_times.front();
            accessors[time_accessor].max[0] = stored_times.back();

            accessors[value_accessor] = {};
            accessors[value_accessor].component_type = cgltf_component_type_r_32f;
            accessors[value_accessor].type = output_type;
            accessors[value_accessor].count = stored_times.size();
            accessors[value_accessor].buffer_view = &views[value_view];

            animation_samplers[clip_index][channel_index] = {};
            animation_samplers[clip_index][channel_index].input = &accessors[time_accessor];
            animation_samplers[clip_index][channel_index].output = &accessors[value_accessor];
            animation_samplers[clip_index][channel_index].interpolation = cgltf_interpolation_type_linear;

            animation_channels[clip_index][channel_index] = {};
            animation_channels[clip_index][channel_index].sampler = &animation_samplers[clip_index][channel_index];
            animation_channels[clip_index][channel_index].target_node =
                &nodes[static_cast<std::size_t>(channel.bone_index)];
            animation_channels[clip_index][channel_index].target_path = path_type;
            ++animation_resource;
        }

        animations[clip_index] = {};
        animations[clip_index].name = own(clip.name);
        animations[clip_index].samplers = animation_samplers[clip_index].data();
        animations[clip_index].samplers_count = animation_samplers[clip_index].size();
        animations[clip_index].channels = animation_channels[clip_index].data();
        animations[clip_index].channels_count = animation_channels[clip_index].size();
    }

    while (writer.bytes.size() % 4 != 0) {
        writer.bytes.push_back(0);
    }

    buffers[0] = {};
    buffers[0].size = writer.bytes.size();
    buffers[0].data = writer.bytes.data();
    buffers[0].data_free_method = cgltf_data_free_method_none;

    scenes[0] = {};
    scenes[0].name = own(skinned.model.name.empty() ? "Scene" : skinned.model.name);
    scenes[0].nodes = scene_nodes.data();
    scenes[0].nodes_count = scene_nodes.size();

    cgltf_data data;
    std::memset(&data, 0, sizeof(data));
    data.file_type = cgltf_file_type_glb;
    data.asset.generator = own("Procedural Character Workshop");
    data.asset.version = own("2.0");
    data.meshes = meshes.data();
    data.meshes_count = meshes.size();
    data.materials = materials.data();
    data.materials_count = materials.size();
    data.accessors = accessors.data();
    data.accessors_count = accessors.size();
    data.buffer_views = views.data();
    data.buffer_views_count = views.size();
    data.buffers = buffers.data();
    data.buffers_count = buffers.size();
    data.nodes = nodes.data();
    data.nodes_count = nodes.size();
    data.skins = skins.data();
    data.skins_count = skins.size();
    data.animations = animations.empty() ? nullptr : animations.data();
    data.animations_count = animations.size();
    data.scenes = scenes.data();
    data.scenes_count = scenes.size();
    data.scene = &scenes[0];
    data.bin = writer.bytes.data();
    data.bin_size = writer.bytes.size();

    cgltf_options options;
    std::memset(&options, 0, sizeof(options));
    options.type = cgltf_file_type_glb;
    const cgltf_result result = cgltf_write_file(&options, path.c_str(), &data);

    for (char* text : owned_strings) {
        delete[] text;
    }

    if (result != cgltf_result_success) {
        return {false, "cgltf failed to write " + path};
    }
    return {true, {}};
}

ExportResult export_skinned_glb(const SkinnedModel& skinned, const std::string& path) {
    return write_skinned_glb(skinned, {}, path);
}

ExportResult export_animated_glb(const SkinnedModel& skinned, const std::vector<AnimationClip>& clips,
                                 const std::string& path) {
    if (clips.empty()) {
        return {false, "animated export requires at least one clip"};
    }
    return write_skinned_glb(skinned, clips, path);
}

}  // namespace pcw
