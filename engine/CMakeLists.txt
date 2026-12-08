add_library(artkit STATIC
    src/application.cpp
    src/gl.cpp
    src/shader.cpp
    src/framebuffer.cpp
    src/points.cpp
    src/post.cpp
    src/recorder.cpp)

target_include_directories(artkit PUBLIC include)
target_include_directories(artkit PRIVATE ${CMAKE_SOURCE_DIR}/third_party/stb)
target_link_libraries(artkit PUBLIC
    glad
    glfw
    glm::glm
    imgui
    nlohmann_json::nlohmann_json)
target_compile_definitions(artkit PUBLIC GLFW_INCLUDE_NONE)
target_compile_definitions(artkit PRIVATE STB_IMAGE_WRITE_IMPLEMENTATION)
