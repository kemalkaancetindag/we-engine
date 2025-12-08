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

FetchContent_Declare(
    SDL2_ttf
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
    GIT_TAG release-2.22.0
)

FetchContent_GetProperties(SDL2_ttf)

if(NOT SDL2_ttf_POPULATED)
    FetchContent_Populate(SDL2_ttf)
    
    message(STATUS "TTF SOURCE DIR ${sdl2_ttf_SOURCE_DIR}")

    file(READ "${sdl2_ttf_SOURCE_DIR}/CMakeLists.txt" SDL_TTF_CMAKE)
    string(REGEX REPLACE "cmake_minimum_required\\(VERSION [0-9.]+\\)"
                         "cmake_minimum_required(VERSION 3.5)"
                         SDL_TTF_CMAKE "${SDL_TTF_CMAKE}")
    file(WRITE "${sdl2_ttf_SOURCE_DIR}/CMakeLists.txt" "${SDL_TTF_CMAKE}")

    add_subdirectory(${sdl2_ttf_SOURCE_DIR} ${sdl2_ttf_BINARY_DIR})
endif()


add_executable(we_engine_editor
    src/main.cpp
)


target_link_libraries(we_engine_editor PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
    SDL2_ttf::SDL2_ttf
    opengl32        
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
