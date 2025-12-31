cmake_minimum_required(VERSION 3.20)

project(RouteFinder VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Dependencies ---
# 1. SFML
add_subdirectory(libs/SFML-2.6.1)

# 2. ImGui
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/libs/imgui-1.90")

# 3. ImGui-SFML
set(IMGUI_SFML_IMGUI_DEMO ON)
set(IMGUI_SFML_FIND_SFML OFF)
add_subdirectory(libs/imgui-sfml-2.6)

# --- Source Files ---
file(GLOB_RECURSE SOURCES 
    "src/*.cpp"
    "src/core/*.cpp"
    "src/ui/*.cpp"
)

# --- Executable ---
add_executable(RouteFinder ${SOURCES})

# --- Include Directories ---
target_include_directories(RouteFinder PRIVATE 
    ${CMAKE_SOURCE_DIR}/include
)

# --- Linking ---
target_link_libraries(RouteFinder PRIVATE 
    sfml-graphics 
    sfml-window 
    sfml-system 
    ImGui-SFML::ImGui-SFML
)

# --- Assets Copy (Post-build) ---
add_custom_command(TARGET RouteFinder POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:RouteFinder>/assets
)

# --- Copy SFML DLLs (Post-build) ---
add_custom_command(TARGET RouteFinder POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:sfml-system>
        $<TARGET_FILE:sfml-window>
        $<TARGET_FILE:sfml-graphics>
        $<TARGET_FILE:ImGui-SFML>
        $<TARGET_FILE_DIR:RouteFinder>
)
