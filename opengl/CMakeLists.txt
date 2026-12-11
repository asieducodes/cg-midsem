include(FetchContent)

FetchContent_Declare(glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4 GIT_SHALLOW TRUE)
FetchContent_Declare(glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.1 GIT_SHALLOW TRUE)

set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw glm)

# GLAD (OpenGL 3.3 Core) is pre-generated and committed in opengl/glad/
add_library(glad STATIC glad/src/glad.c)
target_include_directories(glad PUBLIC glad/include)

add_executable(opengl_renderer
  main.cpp camera.h shader.h sphere_mesh.h)
target_include_directories(opengl_renderer PRIVATE
  ${CMAKE_SOURCE_DIR}/common third_party)
target_link_libraries(opengl_renderer PRIVATE glfw glm::glm glad)
target_compile_definitions(opengl_renderer PRIVATE
  SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
  OUTPUT_DIR="${CMAKE_SOURCE_DIR}/output")
