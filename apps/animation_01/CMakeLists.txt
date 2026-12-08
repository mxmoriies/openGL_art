add_executable(animation_01
    src/main.cpp
    src/lycoris.cpp)

target_link_libraries(animation_01 PRIVATE artkit)

target_compile_definitions(animation_01 PRIVATE
    ARTKIT_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
    ARTKIT_APP_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
