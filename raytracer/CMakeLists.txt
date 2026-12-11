add_executable(raytracer main.cpp)
target_include_directories(raytracer PRIVATE ${CMAKE_SOURCE_DIR}/common)
target_compile_definitions(raytracer PRIVATE OUTPUT_DIR="${CMAKE_SOURCE_DIR}/output")
