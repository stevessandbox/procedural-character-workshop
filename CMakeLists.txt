cmake_minimum_required(VERSION 3.20)

project(procedural_character_workshop
    VERSION 0.9.9
    DESCRIPTION "Procedural Character Workshop"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(pcw_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(pcw_core
    src/workshop.cpp
)
target_include_directories(pcw_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_compile_features(pcw_core PUBLIC cxx_std_17)
pcw_set_warnings(pcw_core)

add_library(pcw_geometry
    src/geometry/validate.cpp
    src/geometry/primitives.cpp
)
target_include_directories(pcw_geometry
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_compile_features(pcw_geometry PUBLIC cxx_std_17)
pcw_set_warnings(pcw_geometry)

add_library(pcw_cgltf
    third_party/cgltf/cgltf_impl.c
)
target_include_directories(pcw_cgltf
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf
)
if(MSVC)
    target_compile_options(pcw_cgltf PRIVATE /W3)
    target_compile_definitions(pcw_cgltf PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

add_library(pcw_humanoid
    src/humanoid/params.cpp
    src/humanoid/humanoid.cpp
    src/humanoid/deformable.cpp
    src/humanoid/head.cpp
    src/humanoid/hands.cpp
)
target_include_directories(pcw_humanoid
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(pcw_humanoid PUBLIC pcw_geometry)
target_compile_features(pcw_humanoid PUBLIC cxx_std_17)
pcw_set_warnings(pcw_humanoid)

add_library(pcw_skeleton
    src/skeleton/skeleton.cpp
    src/skeleton/humanoid_skeleton.cpp
)
target_include_directories(pcw_skeleton
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(pcw_skeleton PUBLIC pcw_humanoid)
target_compile_features(pcw_skeleton PUBLIC cxx_std_17)
pcw_set_warnings(pcw_skeleton)

add_library(pcw_animation
    src/animation/animation.cpp
    src/animation/humanoid_clips.cpp
)
target_include_directories(pcw_animation
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(pcw_animation PUBLIC pcw_skeleton)
target_compile_features(pcw_animation PUBLIC cxx_std_17)
pcw_set_warnings(pcw_animation)

add_library(pcw_skinning
    src/skinning/skinning.cpp
    src/skinning/humanoid_skin.cpp
)
target_include_directories(pcw_skinning
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(pcw_skinning PUBLIC pcw_skeleton)
target_compile_features(pcw_skinning PUBLIC cxx_std_17)
pcw_set_warnings(pcw_skinning)

add_library(pcw_ik
    src/ik/ik.cpp
    src/ik/humanoid_ik.cpp
)
target_include_directories(pcw_ik
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(pcw_ik PUBLIC pcw_animation)
target_compile_features(pcw_ik PUBLIC cxx_std_17)
pcw_set_warnings(pcw_ik)

add_library(pcw_character
    src/character/materials.cpp
    src/character/mesh_ops.cpp
    src/character/poses.cpp
    src/character/clothing.cpp
    src/character/underlayers.cpp
    src/character/mantle.cpp
    src/character/hair.cpp
    src/character/beard.cpp
    src/character/armour.cpp
    src/character/plate_armour.cpp
    src/character/attachments.cpp
    src/character/binding.cpp
    src/character/hard_surface.cpp
    src/character/helmet.cpp
    src/character/shield.cpp
    src/character/emblem.cpp
    src/character/equipment.cpp
    src/character/grips.cpp
    src/character/assembly.cpp
    src/character/justiciar.cpp
    src/character/grip.cpp
    src/character/import_mesh.cpp
)
target_include_directories(pcw_character
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf
)
target_link_libraries(pcw_character PUBLIC pcw_skinning pcw_animation pcw_ik PRIVATE pcw_cgltf)
string(REPLACE "\\" "/" PCW_SOURCE_DIR_POSIX "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(pcw_character PUBLIC "PCW_SOURCE_DIR=\"${PCW_SOURCE_DIR_POSIX}\"")
target_compile_features(pcw_character PUBLIC cxx_std_17)
pcw_set_warnings(pcw_character)

add_library(pcw_export
    src/export/glb.cpp
    src/export/skinned_glb.cpp
)
target_include_directories(pcw_export
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(pcw_export
    PUBLIC
        pcw_geometry
        pcw_skeleton
        pcw_animation
    PRIVATE
        pcw_cgltf
)
target_compile_features(pcw_export PUBLIC cxx_std_17)
pcw_set_warnings(pcw_export)

add_executable(pcw
    src/main.cpp
)
target_link_libraries(pcw PRIVATE pcw_core)

add_executable(pcw_generate_primitives
    examples/generate_primitives.cpp
)
target_link_libraries(pcw_generate_primitives PRIVATE pcw_export)

add_executable(pcw_generate_humanoid
    examples/generate_humanoid.cpp
)
target_link_libraries(pcw_generate_humanoid PRIVATE pcw_humanoid pcw_skeleton pcw_animation pcw_skinning pcw_export)

add_executable(pcw_animate_humanoid
    examples/animate_humanoid.cpp
)
target_link_libraries(pcw_animate_humanoid PRIVATE pcw_skeleton pcw_animation pcw_skinning pcw_export)

add_executable(pcw_generate_character
    examples/generate_character.cpp
)
target_link_libraries(pcw_generate_character PRIVATE pcw_character pcw_export)

add_executable(pcw_demonstrate_ik
    examples/demonstrate_ik.cpp
)
target_link_libraries(pcw_demonstrate_ik PRIVATE pcw_character pcw_ik pcw_skinning pcw_export)

add_executable(pcw_demonstrate_grips
    examples/demonstrate_grips.cpp
)
target_link_libraries(pcw_demonstrate_grips PRIVATE pcw_character pcw_ik pcw_skinning pcw_export)

add_executable(pcw_generate_equipment
    examples/generate_equipment.cpp
)
target_link_libraries(pcw_generate_equipment PRIVATE pcw_character pcw_export)

add_executable(pcw_generate_armour
    examples/generate_armour.cpp
)
target_link_libraries(pcw_generate_armour PRIVATE pcw_character pcw_animation pcw_ik pcw_skinning pcw_export)

add_executable(pcw_generate_mantle
    examples/generate_mantle.cpp
)
target_link_libraries(pcw_generate_mantle PRIVATE pcw_character pcw_animation pcw_skinning pcw_export)

add_executable(pcw_generate_head
    examples/generate_head.cpp
)
target_link_libraries(pcw_generate_head PRIVATE pcw_character pcw_animation pcw_skinning pcw_export)

add_executable(pcw_generate_justiciar
    examples/generate_justiciar.cpp
)
target_link_libraries(pcw_generate_justiciar PRIVATE pcw_character pcw_ik pcw_skinning pcw_export)

include(CTest)
if(BUILD_TESTING)
    add_executable(pcw_tests
        tests/test_foundation.cpp
    )
    target_link_libraries(pcw_tests PRIVATE pcw_core)
    add_test(NAME foundation COMMAND pcw_tests)

    add_executable(pcw_geometry_tests
        tests/test_geometry.cpp
    )
    target_link_libraries(pcw_geometry_tests PRIVATE pcw_geometry)
    add_test(NAME geometry COMMAND pcw_geometry_tests)

    add_executable(pcw_export_tests
        tests/test_export.cpp
    )
    target_link_libraries(pcw_export_tests PRIVATE pcw_export pcw_cgltf)
    target_include_directories(pcw_export_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME export COMMAND pcw_export_tests)

    add_executable(pcw_humanoid_tests
        tests/test_humanoid.cpp
    )
    target_link_libraries(pcw_humanoid_tests PRIVATE pcw_humanoid pcw_export pcw_cgltf)
    target_include_directories(pcw_humanoid_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME humanoid COMMAND pcw_humanoid_tests)

    add_executable(pcw_skeleton_tests
        tests/test_skeleton.cpp
    )
    target_link_libraries(pcw_skeleton_tests PRIVATE pcw_skeleton pcw_export pcw_cgltf)
    target_include_directories(pcw_skeleton_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME skeleton COMMAND pcw_skeleton_tests)

    add_executable(pcw_animation_tests
        tests/test_animation.cpp
    )
    target_link_libraries(pcw_animation_tests PRIVATE pcw_animation pcw_export pcw_cgltf)
    target_include_directories(pcw_animation_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME animation COMMAND pcw_animation_tests)

    add_executable(pcw_skinning_tests
        tests/test_skinning.cpp
    )
    target_link_libraries(pcw_skinning_tests PRIVATE pcw_skinning pcw_animation pcw_export pcw_cgltf)
    target_include_directories(pcw_skinning_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME skinning COMMAND pcw_skinning_tests)

    add_executable(pcw_character_tests
        tests/test_character.cpp
    )
    target_link_libraries(pcw_character_tests PRIVATE pcw_character pcw_export pcw_cgltf)
    target_include_directories(pcw_character_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME character COMMAND pcw_character_tests)

    add_executable(pcw_ik_tests
        tests/test_ik.cpp
    )
    target_link_libraries(pcw_ik_tests PRIVATE pcw_character pcw_ik pcw_skinning pcw_export pcw_cgltf)
    target_include_directories(pcw_ik_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME ik COMMAND pcw_ik_tests)

    add_executable(pcw_grip_tests
        tests/test_grips.cpp
    )
    target_link_libraries(pcw_grip_tests PRIVATE pcw_character pcw_ik pcw_skinning pcw_export pcw_cgltf)
    target_include_directories(pcw_grip_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME grips COMMAND pcw_grip_tests)

    add_executable(pcw_equipment_tests
        tests/test_equipment.cpp
    )
    target_link_libraries(pcw_equipment_tests PRIVATE pcw_character pcw_export pcw_cgltf)
    target_include_directories(pcw_equipment_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME equipment COMMAND pcw_equipment_tests)

    add_executable(pcw_armour_tests
        tests/test_armour.cpp
    )
    target_link_libraries(pcw_armour_tests PRIVATE pcw_character pcw_ik pcw_skinning pcw_export pcw_cgltf)
    target_include_directories(pcw_armour_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME armour COMMAND pcw_armour_tests)

    add_executable(pcw_mantle_tests
        tests/test_mantle.cpp
    )
    target_link_libraries(pcw_mantle_tests PRIVATE pcw_character pcw_skinning pcw_export pcw_cgltf)
    target_include_directories(pcw_mantle_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME mantle COMMAND pcw_mantle_tests)

    add_executable(pcw_head_tests
        tests/test_head.cpp
    )
    target_link_libraries(pcw_head_tests PRIVATE pcw_character pcw_skinning pcw_export pcw_cgltf)
    target_include_directories(pcw_head_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME head COMMAND pcw_head_tests)

    add_executable(pcw_justiciar_tests
        tests/test_justiciar.cpp
    )
    target_link_libraries(pcw_justiciar_tests PRIVATE pcw_character pcw_ik pcw_skinning pcw_export pcw_cgltf)
    target_include_directories(pcw_justiciar_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME justiciar COMMAND pcw_justiciar_tests)

    add_executable(pcw_import_tests
        tests/test_import.cpp
    )
    target_link_libraries(pcw_import_tests PRIVATE pcw_character pcw_skinning pcw_export pcw_cgltf)
    target_include_directories(pcw_import_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf)
    add_test(NAME import COMMAND pcw_import_tests)
endif()
