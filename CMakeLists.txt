cmake_minimum_required(VERSION 3.16)
project(OrbitLauncher3D LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Teammates can override this at configure time: -DFREEGLUT_ROOT=C:/path/to/freeglut
set(FREEGLUT_ROOT "" CACHE PATH "Optional root directory of a FreeGLUT installation")

find_package(OpenGL REQUIRED)

# Search order for CMake-packaged FreeGLUT
set(_fg_search_paths "${CMAKE_SOURCE_DIR}/libs/freeglut")
if(MINGW)
    # Guard MinGW-built preinstall so MSVC never picks up a .a archive
    list(APPEND _fg_search_paths "D:/Development/Libraries/freeglut-install")
endif()
if(FREEGLUT_ROOT)
    list(INSERT _fg_search_paths 0 "${FREEGLUT_ROOT}")
endif()

find_package(FreeGLUT CONFIG QUIET PATHS ${_fg_search_paths})

set(ORBIT_SOURCES
    src/main.cpp
    src/Physics.cpp
    src/Level.cpp
    src/Game.cpp
    src/Renderer.cpp
    src/Visuals.cpp
    src/HUD.cpp
)

set(ORBIT_HEADERS
    src/Math3D.h
    src/Physics.h
    src/Level.h
    src/Game.h
    src/Renderer.h
    src/Visuals.h
    src/HUD.h
)

add_executable(OrbitLauncher3D ${ORBIT_SOURCES} ${ORBIT_HEADERS})

target_include_directories(OrbitLauncher3D PRIVATE "${CMAKE_SOURCE_DIR}/src")

target_compile_definitions(OrbitLauncher3D PRIVATE _USE_MATH_DEFINES)
if(WIN32)
    target_compile_definitions(OrbitLauncher3D PRIVATE NOMINMAX)
endif()

if(MSVC)
    target_compile_options(OrbitLauncher3D PRIVATE /W4)
else()
    target_compile_options(OrbitLauncher3D PRIVATE -Wall -Wextra)
endif()

# Link OpenGL + GLU
target_link_libraries(OrbitLauncher3D PRIVATE OpenGL::GL)
if(TARGET OpenGL::GLU)
    target_link_libraries(OrbitLauncher3D PRIVATE OpenGL::GLU)
elseif(WIN32)
    target_link_libraries(OrbitLauncher3D PRIVATE glu32)
endif()

# Link FreeGLUT:
# 1) CMake-packaged FreeGLUT (prefers static so no DLL copy is needed)
if(TARGET FreeGLUT::freeglut_static)
    message(STATUS "FreeGLUT: using FreeGLUT::freeglut_static")
    target_link_libraries(OrbitLauncher3D PRIVATE FreeGLUT::freeglut_static)
elseif(TARGET FreeGLUT::freeglut)
    message(STATUS "FreeGLUT: using FreeGLUT::freeglut (shared)")
    target_link_libraries(OrbitLauncher3D PRIVATE FreeGLUT::freeglut)
    add_custom_command(TARGET OrbitLauncher3D POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:FreeGLUT::freeglut>"
            "$<TARGET_FILE_DIR:OrbitLauncher3D>"
        COMMENT "Copying FreeGLUT runtime DLL to output directory"
    )
else()
    # 2) Manual local fallback (e.g., prebuilt headers + libs placed in libs/freeglut/)
    find_path(FREEGLUT_INCLUDE_DIR
        NAMES GL/freeglut.h
        HINTS "${FREEGLUT_ROOT}" "${CMAKE_SOURCE_DIR}/libs/freeglut"
        PATH_SUFFIXES include
        NO_DEFAULT_PATH
    )
    find_library(FREEGLUT_LIBRARY
        NAMES freeglut freeglut_static libfreeglut libfreeglut_static
        HINTS "${FREEGLUT_ROOT}" "${CMAKE_SOURCE_DIR}/libs/freeglut"
        PATH_SUFFIXES lib lib/x64 lib/x86
        NO_DEFAULT_PATH
    )

    if(FREEGLUT_INCLUDE_DIR AND FREEGLUT_LIBRARY)
        message(STATUS "FreeGLUT (local fallback): include=${FREEGLUT_INCLUDE_DIR}, lib=${FREEGLUT_LIBRARY}")
        target_include_directories(OrbitLauncher3D PRIVATE "${FREEGLUT_INCLUDE_DIR}")
        target_link_libraries(OrbitLauncher3D PRIVATE "${FREEGLUT_LIBRARY}")

        if(FREEGLUT_LIBRARY MATCHES "static")
            target_compile_definitions(OrbitLauncher3D PRIVATE FREEGLUT_STATIC)
            if(WIN32)
                target_link_libraries(OrbitLauncher3D PRIVATE winmm gdi32)
            endif()
        elseif(WIN32)
            find_file(FREEGLUT_DLL
                NAMES freeglut.dll libfreeglut.dll
                HINTS "${FREEGLUT_ROOT}" "${CMAKE_SOURCE_DIR}/libs/freeglut"
                PATH_SUFFIXES bin bin/x64 bin/x86
                NO_DEFAULT_PATH
            )
            if(FREEGLUT_DLL)
                add_custom_command(TARGET OrbitLauncher3D POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${FREEGLUT_DLL}"
                        "$<TARGET_FILE_DIR:OrbitLauncher3D>"
                    COMMENT "Copying FreeGLUT DLL (${FREEGLUT_DLL}) to output directory"
                )
            endif()
        endif()
    else()
        # 3) Zero-setup FetchContent fallback (ideal for Visual Studio / fresh machines)
        message(STATUS "FreeGLUT: not found locally; fetching and building FreeGLUT v3.8.0 from source via FetchContent")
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

        target_include_directories(OrbitLauncher3D PRIVATE "${freeglut_SOURCE_DIR}/include")
        target_link_libraries(OrbitLauncher3D PRIVATE freeglut_static)
    endif()
endif()
