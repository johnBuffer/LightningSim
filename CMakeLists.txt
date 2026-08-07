cmake_minimum_required(VERSION 3.18)
project(Lightning LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(BUILD_SHARED_LIBS OFF)
set(SFML_USE_SYSTEM_DEPS OFF)

include(FetchContent)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON)

FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.1.0
        GIT_SHALLOW ON)

set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SFML)

file(GLOB_RECURSE sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

add_executable(lightning ${sources})

target_include_directories(lightning PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(lightning PRIVATE
        SFML::Graphics
        SFML::Audio
)
target_compile_features(lightning PRIVATE cxx_std_20)

# System monitor widget reads GPU utilization from the IORegistry on macOS.
if(APPLE)
    target_link_libraries(lightning PRIVATE
        "-framework IOKit"
        "-framework CoreFoundation"
    )
endif()

# Linux static linkage of the C++/GCC runtime + SFML's system dependencies.
if(UNIX AND NOT APPLE)
    target_compile_definitions(lightning PRIVATE SFML_STATIC)
    target_link_options(lightning PRIVATE
        -static-libgcc
        -static-libstdc++
    )

    find_package(Threads REQUIRED)
    find_package(OpenGL REQUIRED)

    target_link_libraries(lightning PRIVATE
        Threads::Threads
        OpenGL::GL
        ${CMAKE_DL_LIBS}
        # X11 display stack
        X11
        Xrandr
        Xcursor
        Xi
        # Audio (OpenAL + codec deps pulled in by SFML audio)
        udev
        # Font rendering
        freetype
    )
endif()

# Copy the resource directory (fonts, sounds, textures) next to the binary so
# the app can find "res/..." at runtime. Skipped if src/res/ is not present.
add_custom_command(
    TARGET lightning
    COMMENT "Copy res directory"
    POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/res $<TARGET_FILE_DIR:lightning>/res
    VERBATIM)
