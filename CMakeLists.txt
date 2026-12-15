cmake_minimum_required(VERSION 3.16)
project(OrbitLauncher3D LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build optimized code unless the IDE or command line asks for something else.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

# --- FreeGLUT: use an installed static package, otherwise download and build it ---

set(FREEGLUT_ROOT "" CACHE PATH "Optional root directory of a FreeGLUT installation")
set(freeglut_paths ${FREEGLUT_ROOT})
if(MINGW)
    # This install holds MinGW libraries, which MSVC cannot link.
    list(APPEND freeglut_paths "D:/Development/Libraries/freeglut-install")
endif()
find_package(OpenGL REQUIRED)
find_package(FreeGLUT CONFIG QUIET PATHS ${freeglut_paths})

if(TARGET FreeGLUT::freeglut_static)
    set(freeglut_target FreeGLUT::freeglut_static)
else()
    message(STATUS "FreeGLUT not found locally: downloading v3.8.0")
    include(FetchContent)
    set(FREEGLUT_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
    set(FREEGLUT_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(FREEGLUT_BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        freeglut
        URL https://github.com/freeglut/freeglut/archive/refs/tags/v3.8.0.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(freeglut)
    set(freeglut_include "${freeglut_SOURCE_DIR}/include")
    set(freeglut_target freeglut_static)
endif()

# --- Game rules and physics, shared by the game and its tests ---

add_library(OrbitCore STATIC
    src/Game.cpp src/Game.h
    src/Level.cpp src/Level.h
    src/Menu.cpp src/Menu.h
    src/Physics.cpp src/Physics.h
    src/Records.cpp src/Records.h
    src/Math3D.h
)
target_include_directories(OrbitCore PUBLIC src ${freeglut_include})
target_link_libraries(OrbitCore PUBLIC ${freeglut_target} OpenGL::GL OpenGL::GLU)
if(WIN32)
    # Stop windows.h from defining min/max macros that break std::min and std::max.
    target_compile_definitions(OrbitCore PUBLIC NOMINMAX)
    target_link_libraries(OrbitCore PUBLIC gdi32)
endif()

add_executable(OrbitLauncher3D
    src/main.cpp
    src/Renderer.cpp src/Renderer.h
    src/Camera.cpp src/Camera.h
    src/Planet.cpp src/Planet.h
    src/Textures.cpp src/Textures.h
    src/Noise.cpp src/Noise.h
    src/Shapes.cpp src/Shapes.h
    src/Visuals.cpp src/Visuals.h
    src/Spacecraft.cpp src/Spacecraft.h
    src/Ui.cpp src/Ui.h
    src/HUD.cpp src/HUD.h
    src/MenuView.cpp src/MenuView.h
    src/Sound.cpp src/Sound.h
)
target_link_libraries(OrbitLauncher3D PRIVATE OrbitCore)
if(WIN32)
    target_sources(OrbitLauncher3D PRIVATE assets/app.rc)
    target_link_libraries(OrbitLauncher3D PRIVATE winmm)
endif()

if(NOT MSVC)
    # Painting the planet textures takes many times longer unoptimized, even in Debug builds.
    set_source_files_properties(src/Textures.cpp src/Noise.cpp PROPERTIES COMPILE_OPTIONS -O2)
endif()

enable_testing()
add_executable(OrbitTests tests/OrbitTests.cpp)
target_link_libraries(OrbitTests PRIVATE OrbitCore)
add_test(NAME OrbitTests COMMAND OrbitTests)
