cmake_minimum_required(VERSION 3.24)
project(Monte VERSION 1.0.0 LANGUAGES C CXX)

include(FetchContent)
if(WIN32)
    include(cmake/WindowsDependencies.cmake)
else()
    find_package(glfw3 REQUIRED)
    find_package(glm REQUIRED)
    find_package(assimp REQUIRED)
    find_path(STB_INCLUDE_DIR stb_image.h PATH_SUFFIXES stb REQUIRED)
endif()

FetchContent_Declare(glad
    URL https://codeload.github.com/Dav1dde/glad/tar.gz/refs/tags/v2.0.8
    URL_HASH SHA256=44f06f9195427c7017f5028d0894f57eb216b0a8f7c4eda7ce883732aeb2d0fc
    SOURCE_SUBDIR cmake
)
FetchContent_MakeAvailable(glad)
glad_add_library(glad_gl_core_46 STATIC REPRODUCIBLE API gl:core=4.6 EXTENSIONS NONE)

FetchContent_Declare(imgui
    URL https://codeload.github.com/ocornut/imgui/tar.gz/refs/tags/v1.91.9b
    URL_HASH SHA256=8e1bbc76c71d74fef2fb85db7e7ca8eba13d6a86623c54992b60162db554ffdb
)
FetchContent_MakeAvailable(imgui)
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR})
target_link_libraries(imgui PRIVATE glfw ${CMAKE_DL_LIBS})

add_executable(monte src/main.cpp)
target_compile_features(monte PRIVATE cxx_std_20)
target_include_directories(monte SYSTEM PRIVATE ${STB_INCLUDE_DIR})
target_link_libraries(monte PRIVATE assimp::assimp imgui glfw glm::glm glad_gl_core_46)
target_compile_definitions(monte PRIVATE GLFW_INCLUDE_NONE MONTE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_compile_definitions(monte PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()
if(MINGW)
    # Keep the MinGW runtime DLLs out of the launch requirements.
    target_link_options(monte PRIVATE -static)
endif()
