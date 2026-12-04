#
# Core
#

set(SOURCES
Source/Core/Application.h
Source/Core/Application.cpp
Source/Core/Window.h
Source/Core/Window.cpp
Source/Core/Layer.h
Source/Core/Layer.cpp
Source/Core/Event.h
Source/Core/WindowEvents.h
Source/Core/InputEvents.h
Source/Core/Renderer/Shader.h
Source/Core/Renderer/Shader.cpp
Source/Core/Renderer/GLUtils.h
Source/Core/Renderer/GLUtils.cpp
)

add_library(Core STATIC)

target_sources(Core PRIVATE ${SOURCES})

# Match IDE filters to directory structure on disk
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${SOURCES})

add_compile_definitions(
    GLFW_INCLUDE_NONE
)

target_link_libraries(Core PUBLIC glfw)
target_link_libraries(Core PUBLIC glad)
target_link_libraries(Core PUBLIC glm::glm)

target_include_directories(Core PUBLIC "Source")
