#
# Dependencies
#
include(FetchContent)

# GLFW: window + OpenGL context
find_package(glfw3 3.4 QUIET)
if (NOT glfw3_FOUND)
    set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
            glfw
            GIT_REPOSITORY https://github.com/glfw/glfw.git
            GIT_TAG        3.4
            GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glfw)
endif()

# OpenGL
find_package(OpenGL REQUIRED)

# GLAD 2: OpenGL 4.6 core function loader (generated at build time)
FetchContent_Declare(
        glad
        GIT_REPOSITORY https://github.com/Dav1dde/glad.git
        GIT_TAG        v2.0.8
        GIT_SHALLOW    TRUE
        SOURCE_SUBDIR  cmake
)
FetchContent_MakeAvailable(glad)
glad_add_library(glad STATIC REPRODUCIBLE EXCLUDE_FROM_ALL LOADER API gl:core=4.6)
set_target_properties(glad PROPERTIES FOLDER "Dependencies")

# GLM: header-only vector/matrix math
find_package(glm 1.0.1 QUIET)
if (NOT glm_FOUND)
    FetchContent_Declare(
            glm
            GIT_REPOSITORY https://github.com/g-truc/glm.git
            GIT_TAG        1.0.1
            GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glm)
    set_target_properties(glm PROPERTIES FOLDER "Dependencies")
endif()
