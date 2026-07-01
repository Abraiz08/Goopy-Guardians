# ###################
# gl3w
# ###################
include(gl3w.cmake)

# ###################
# glfw
# ###################
include(glfw.cmake)

# ###################
# glm
# ###################
include(glm.cmake)

# ###################
# json
# ###################
include(json.cmake)

# ###################
# EnTT
# ###################
add_subdirectory(entt)

# ###################
# stbi
# ###################
add_subdirectory(stb_image)

# ###################
# freetype
# ###################
add_subdirectory(freetype)

# ###################
# ImGui
# ###################
include(imgui.cmake)

# ###################
# miniaudio
# ###################
add_subdirectory(miniaudio)
