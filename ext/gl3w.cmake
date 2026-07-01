# *************************
# gl3w library
# *************************
include(FetchContent)
FetchContent_Declare(
    gl3w
    GIT_REPOSITORY https://github.com/Sebastian-Dawid/gl3w.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(gl3w)

