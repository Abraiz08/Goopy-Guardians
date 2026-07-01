set_property(GLOBAL PROPERTY USE_FOLDERS ON)

include(FetchContent)

# ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
# file(GLOB SOURCE_FILES
#   ${CMAKE_SOURCE_DIR}/src/*.cpp
#   ${CMAKE_SOURCE_DIR}/inc/*.hpp
#   ${CMAKE_SOURCE_DIR}/inc/*.inl
#   ${CMAKE_SOURCE_DIR}/src/imgui/*.cpp
#   ${CMAKE_SOURCE_DIR}/inc/imgui/*.hpp
# )
# add_executable(${PROJECT_NAME} ${SOURCE_FILES})
# target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/inc/)
# ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

# Create executable
add_executable(${PROJECT_NAME})

target_sources(${PROJECT_NAME}
  PRIVATE
    # --- Source files ---
    "${CMAKE_SOURCE_DIR}/src/main.cpp"
    "${CMAKE_SOURCE_DIR}/src/game.cpp"
    "${CMAKE_SOURCE_DIR}/src/menu_runtime.cpp"
    "${CMAKE_SOURCE_DIR}/src/tutorial_menu_runtime.cpp"
    "${CMAKE_SOURCE_DIR}/src/game_grid.cpp"
    "${CMAKE_SOURCE_DIR}/src/render_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/resource_manager.cpp"
    "${CMAKE_SOURCE_DIR}/src/coordinate_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/collision_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/physics_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/input_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/player_movement_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/player_interaction_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/enemy_movement_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/enemy_cleanup_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/enemy_manager.cpp"
    "${CMAKE_SOURCE_DIR}/src/spawn_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/goop_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/pathfinding_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/projectile_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/tower_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/build_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/hive_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/mineral_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/holding_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/camera_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/ui_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/wave_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/item_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/spawn_decision_tree.cpp"
    "${CMAKE_SOURCE_DIR}/src/enhancer_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/animation_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/animation_bank.cpp"
    "${CMAKE_SOURCE_DIR}/src/freeze_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/drop_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/audio_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/particle_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/tower_particle_emitter_manager.cpp"
    "${CMAKE_SOURCE_DIR}/src/boss_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/alert_system.cpp"

    # --- TUTORIALS ---
    "${CMAKE_SOURCE_DIR}/src/tutorials/tutorial_1.cpp"
    "${CMAKE_SOURCE_DIR}/src/tutorials/tutorial_2.cpp"
    "${CMAKE_SOURCE_DIR}/src/tutorials/tutorial_3.cpp"
    "${CMAKE_SOURCE_DIR}/src/tutorials/tutorial_4.cpp"
    "${CMAKE_SOURCE_DIR}/src/tutorials/tutorial_5.cpp"
    "${CMAKE_SOURCE_DIR}/src/tutorials/tutorial_6.cpp"


    # --- ENHANCERS ---
    "${CMAKE_SOURCE_DIR}/src/items/enhancer_item.cpp"

    # --- TOOLS ---
    "${CMAKE_SOURCE_DIR}/src/tools/wrench_tool.cpp"
    "${CMAKE_SOURCE_DIR}/src/tools/magnet_tool.cpp"

    # --- MODULES ---
    "${CMAKE_SOURCE_DIR}/src/modules/module.cpp"
    "${CMAKE_SOURCE_DIR}/src/modules/base_module.cpp"
    "${CMAKE_SOURCE_DIR}/src/modules/sniper_module.cpp"
    "${CMAKE_SOURCE_DIR}/src/modules/radial_module.cpp"
    "${CMAKE_SOURCE_DIR}/src/modules/mortar_module.cpp"
    "${CMAKE_SOURCE_DIR}/src/modules/aerial_module.cpp"

    # --- ITEMS ---
    "${CMAKE_SOURCE_DIR}/src/items/module_item.cpp"

    # --- TOOLS ---
    "${CMAKE_SOURCE_DIR}/src/tools/freeze_tool.cpp"
    "${CMAKE_SOURCE_DIR}/src/tools/portal_gun_tool.cpp"

    # --- PORTAL ---
    "${CMAKE_SOURCE_DIR}/src/portal_system.cpp"

    # --- COLLISION ---
    "${CMAKE_SOURCE_DIR}/src/collision_mesh.cpp"

    # --- ImGui sources ---
    "${CMAKE_SOURCE_DIR}/src/imgui/imgui_system.cpp"
    "${CMAKE_SOURCE_DIR}/src/imgui/imgui_entity_list.cpp"
    "${CMAKE_SOURCE_DIR}/src/imgui/imgui_player_info.cpp"
    "${CMAKE_SOURCE_DIR}/src/imgui/imgui_particle_list.cpp"
    "${CMAKE_SOURCE_DIR}/src/imgui/imgui_wave_manager.cpp"
    "${CMAKE_SOURCE_DIR}/src/imgui/imgui_cheat_menu.cpp"

  PRIVATE
    # --- Header files ---
    FILE_SET HEADERS
    TYPE HEADERS
    BASE_DIRS
      "${CMAKE_SOURCE_DIR}/inc"
    FILES
      "${CMAKE_SOURCE_DIR}/inc/macros.hpp"
      "${CMAKE_SOURCE_DIR}/inc/runtime.hpp"
      "${CMAKE_SOURCE_DIR}/inc/game.hpp"
      "${CMAKE_SOURCE_DIR}/inc/menu_runtime.hpp"
      "${CMAKE_SOURCE_DIR}/inc/tutorial_menu_runtime.hpp"
      "${CMAKE_SOURCE_DIR}/inc/game_grid.hpp"
      "${CMAKE_SOURCE_DIR}/inc/render_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/coordinate_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/collision_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/physics_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/input_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/player_movement_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/player_interaction_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/enemy_movement_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/enemy_cleanup_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/enemy_manager.hpp"
      "${CMAKE_SOURCE_DIR}/inc/spawn_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/goop_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/pathfinding_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/projectile_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/projectile_system.inl"
      "${CMAKE_SOURCE_DIR}/inc/tower_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/build_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/hive_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/mineral_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/components.hpp"
      "${CMAKE_SOURCE_DIR}/inc/components.inl"
      "${CMAKE_SOURCE_DIR}/inc/project_path.hpp"
      "${CMAKE_SOURCE_DIR}/inc/holding_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/holding_system.inl"
      "${CMAKE_SOURCE_DIR}/inc/camera_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/ui_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/wave_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/item_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/spawn_decision_tree.hpp"
      "${CMAKE_SOURCE_DIR}/inc/enhancer_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/animation_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/animation_bank.hpp"
      "${CMAKE_SOURCE_DIR}/inc/drop_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/drop_system.inl"
      "${CMAKE_SOURCE_DIR}/inc/audio_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/particle_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/tower_particle_emitter_manager.hpp"
      "${CMAKE_SOURCE_DIR}/inc/boss_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/alert_system.hpp"

      # --- TUTORIALS ---
      "${CMAKE_SOURCE_DIR}/inc/tutorials/tutorial.hpp"
      "${CMAKE_SOURCE_DIR}/inc/tutorials/tutorial_1.hpp"
      "${CMAKE_SOURCE_DIR}/inc/tutorials/tutorial_2.hpp"
      "${CMAKE_SOURCE_DIR}/inc/tutorials/tutorial_3.hpp"
      "${CMAKE_SOURCE_DIR}/inc/tutorials/tutorial_4.hpp"
      "${CMAKE_SOURCE_DIR}/inc/tutorials/tutorial_5.hpp"
      "${CMAKE_SOURCE_DIR}/inc/tutorials/tutorial_6.hpp"

      
      # --- ENHANCERS ---
      "${CMAKE_SOURCE_DIR}/inc/items/enhancer_item.hpp"

      # --- TOOLS ---
      "${CMAKE_SOURCE_DIR}/inc/tools/wrench_tool.hpp"
      "${CMAKE_SOURCE_DIR}/inc/tools/magnet_tool.hpp"

      # --- MODULES ---
      "${CMAKE_SOURCE_DIR}/inc/modules/module.hpp"
      "${CMAKE_SOURCE_DIR}/inc/modules/module.inl"
      "${CMAKE_SOURCE_DIR}/inc/modules/base_module.hpp"
      "${CMAKE_SOURCE_DIR}/inc/modules/sniper_module.hpp"
      "${CMAKE_SOURCE_DIR}/inc/modules/radial_module.hpp"
      "${CMAKE_SOURCE_DIR}/inc/modules/mortar_module.hpp"
      "${CMAKE_SOURCE_DIR}/inc/modules/aerial_module.hpp"

      # --- ITEMS ---
      "${CMAKE_SOURCE_DIR}/inc/items/item.hpp"
      "${CMAKE_SOURCE_DIR}/inc/items/module_item.hpp"

      # --- TOOLS ---
      "${CMAKE_SOURCE_DIR}/inc/tools/freeze_tool.hpp"
      "${CMAKE_SOURCE_DIR}/inc/tools/portal_gun_tool.hpp"

      # --- PORTAL ---
      "${CMAKE_SOURCE_DIR}/inc/portal_system.hpp"

      # --- COLLISION ---
      "${CMAKE_SOURCE_DIR}/inc/collision_mesh.hpp"

      # --- FREEZE --- 
      "${CMAKE_SOURCE_DIR}/inc/freeze_system.hpp"

      # --- ImGui headers ---
      "${CMAKE_SOURCE_DIR}/inc/imgui/imgui_system.hpp"
      "${CMAKE_SOURCE_DIR}/inc/imgui/imgui_entity_list.hpp"
      "${CMAKE_SOURCE_DIR}/inc/imgui/imgui_player_info.hpp"
      "${CMAKE_SOURCE_DIR}/inc/imgui/imgui_particle_list.hpp"
      "${CMAKE_SOURCE_DIR}/inc/imgui/imgui_wave_manager.hpp"
      "${CMAKE_SOURCE_DIR}/inc/imgui/imgui_cheat_menu.hpp"
)

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/inc)

# ############
# clang-format
# ############
find_program(CXX_CLANG_FORMAT clang-format)
if (CXX_CLANG_FORMAT)
  # this will actually format the code
  add_custom_target(format
    ALL ${CXX_CLANG_FORMAT} --verbose -style=file -i "$<FILTER:$<LIST:APPEND,$<TARGET_PROPERTY:${PROJECT_NAME},HEADER_SET>,$<TARGET_PROPERTY:${PROJECT_NAME},SOURCES>>,INCLUDE,^${CMAKE_SOURCE_DIR}/?(src|inc)/.*$>"
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Fixing formatting errors..."
    COMMAND_EXPAND_LISTS
    SOURCES "${CMAKE_SOURCE_DIR}/.clang-format"
  )
  add_dependencies(${PROJECT_NAME} format)
endif()

# ##########
# clang-tidy
# ##########
set_target_properties(PROPERTIES CXX_CLANG_TIDY "clang-tidy -p ${CMAKE_SOURCE_DIR}/build")

# configure macros
set(IMGUI_VIEWPORTS_ENABLED ON CACHE BOOL "Change this variable to OFF to disable ImGui viewports")
target_compile_definitions(
  ${PROJECT_NAME}
  PRIVATE
    $<$<CONFIG:Debug>:DEBUG_BUILD> # if CMAKE_BUILD_TYPE=Debug, then defines DEBUG_BUILD macro
    IMGUI_VIEWPORTS_ENABLED=$<BOOL:$CACHE{IMGUI_VIEWPORTS_ENABLED}>
)

# *************************
# EnTT library
# *************************
target_link_libraries(${PROJECT_NAME} PRIVATE EnTT::EnTT)

# *************************
# gl3w library
# *************************
target_link_libraries(${PROJECT_NAME} PRIVATE gl3w)

# *************************
# glfw library 
# *************************
target_link_libraries(${PROJECT_NAME} PRIVATE glfw)

# *************************
# OpenGL
# *************************
find_package(OpenGL REQUIRED)
if(OPENGL_FOUND)
    target_include_directories(${PROJECT_NAME} PUBLIC ${OPENGL_INCLUDE_DIR})
    target_link_libraries(${PROJECT_NAME} PUBLIC ${OPENGL_gl_LIBRARY})
endif()

# *************************
# stb_image
# *************************
target_link_libraries(${PROJECT_NAME} PRIVATE stbi)

# *************************
# glm
# *************************
target_link_libraries(${PROJECT_NAME} PRIVATE glm::glm)

# *************************
# freetype
# *************************
target_link_libraries(${PROJECT_NAME} PRIVATE freetype)

# *************************
# json
# *************************
target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json::nlohmann_json)

# *************************
# mac stuff
# *************************
if(APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "-framework Cocoa"
        "-framework OpenGL"
        "-framework IOKit"
        "-framework CoreVideo"
    )
endif()

# #########################
# imgui
# #########################
target_link_libraries(${PROJECT_NAME} PRIVATE imgui)


# #########################
# miniaudio
# #########################
target_link_libraries(${PROJECT_NAME} PRIVATE miniaudio)


# #########################
# for Oleg's dev env to generate code-traversal tooling
# #########################
set(OLEG OFF CACHE BOOL "Oleg's Build Options")
if($CACHE{OLEG})
add_custom_command(
  TARGET ${PROJECT_NAME}
  POST_BUILD
  COMMAND "./gen_cscope.sh"
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  COMMENT "Generating cscope files..."
)
endif()
