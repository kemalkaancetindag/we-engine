cmake_minimum_required(VERSION 3.16)

project(we_engine_editor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    SDL2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-2.30.5
)

FetchContent_MakeAvailable(SDL2)

add_executable(we_engine_editor
    src/main.cpp
)

target_link_libraries(we_engine_editor PRIVATE
    SDL2::SDL2
    SDL2::SDL2main    
)


add_custom_command(TARGET we_engine_editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:we_engine_editor>/assets
)


add_custom_command(TARGET we_engine_editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL2::SDL2>
            $<TARGET_FILE_DIR:we_engine_editor>
)


add_custom_command(TARGET we_engine_editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_BINARY_DIR}/_deps/sdl2_ttf-build/Debug/SDL2_ttfd.dll"
            $<TARGET_FILE_DIR:we_engine_editor>/SDL2_ttfd.dll
)
