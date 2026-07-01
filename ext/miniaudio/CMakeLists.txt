# ###################
# miniaudio
# ##################
add_library(
  miniaudio
  INTERFACE
)
target_include_directories(miniaudio INTERFACE "${CMAKE_SOURCE_DIR}/ext/miniaudio")
set_target_properties(
  miniaudio
  PROPERTIES LINKER_LANGUAGE CXX)
