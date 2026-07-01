# ###################
# ImGui
# ##################
add_library(
  imgui
  STATIC
)
target_sources(
  imgui
  PUBLIC
    "${CMAKE_SOURCE_DIR}/ext/imgui/backends/imgui_impl_glfw.cpp"
    "${CMAKE_SOURCE_DIR}/ext/imgui/backends/imgui_impl_opengl3.cpp"
    "${CMAKE_SOURCE_DIR}/ext/imgui/imgui.cpp"
    "${CMAKE_SOURCE_DIR}/ext/imgui/imgui_tables.cpp"
    "${CMAKE_SOURCE_DIR}/ext/imgui/imgui_widgets.cpp"
    "${CMAKE_SOURCE_DIR}/ext/imgui/imgui_draw.cpp"
    "${CMAKE_SOURCE_DIR}/ext/imgui/imgui_demo.cpp"
  PRIVATE
    FILE_SET imgui_private
    TYPE HEADERS
    BASE_DIRS
    #      "${CMAKE_SOURCE_DIR}/ext/imgui/backends"
      "${CMAKE_SOURCE_DIR}/ext/imgui"
    FILES
      "${CMAKE_SOURCE_DIR}/ext/imgui/backends/imgui_impl_glfw.h"
      "${CMAKE_SOURCE_DIR}/ext/imgui/backends/imgui_impl_opengl3.h"
      "${CMAKE_SOURCE_DIR}/ext/imgui/imgui_internal.h"
  PUBLIC
    FILE_SET imgui_public
    TYPE HEADERS
    BASE_DIRS
      "${CMAKE_SOURCE_DIR}/ext/imgui"
    FILES
      "${CMAKE_SOURCE_DIR}/ext/imgui/imconfig.h"
      "${CMAKE_SOURCE_DIR}/ext/imgui/imgui.h"
      "${CMAKE_SOURCE_DIR}/ext/imgui/imstb_rectpack.h"
      "${CMAKE_SOURCE_DIR}/ext/imgui/imstb_textedit.h"
      "${CMAKE_SOURCE_DIR}/ext/imgui/imstb_truetype.h"
)
target_include_directories(imgui PUBLIC "${CMAKE_SOURCE_DIR}/ext/imgui")
target_include_directories(
  imgui
  PUBLIC
    "${CMAKE_SOURCE_DIR}/ext/imgui"
  PRIVATE
    "${CMAKE_SOURCE_DIR}/ext/imgui/backends"
)

target_link_libraries(imgui PRIVATE glfw)

