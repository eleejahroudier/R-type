# --------------------------------------------------
# Project Build
# --------------------------------------------------
cmake_minimum_required(VERSION 3.15)

set(CMAKE_POLICY_DEFAULT_CMP0000 NEW)
if(POLICY CMP0000)
    cmake_policy(SET CMP0000 NEW)
endif()

project(MyProject LANGUAGES CXX)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_SKIP_INSTALL_RULES ON CACHE BOOL "Skip generation of install rules" FORCE)

# --------------------------------------------------
# CPM.cmake : Automatic download
# --------------------------------------------------
if(NOT EXISTS "${CMAKE_BINARY_DIR}/cmake/CPM.cmake")
    file(DOWNLOAD
        https://github.com/cpm-cmake/CPM.cmake/releases/latest/download/CPM.cmake
        "${CMAKE_BINARY_DIR}/cmake/CPM.cmake"
        TLS_VERIFY ON
    )
endif()
include(${CMAKE_BINARY_DIR}/cmake/CPM.cmake)

# --------------------------------------------------
# CPM Dependencies
# --------------------------------------------------

# SDL2
CPMAddPackage(
    NAME SDL2
    GITHUB_REPOSITORY libsdl-org/SDL
    GIT_TAG release-2.28.5
    OPTIONS
        "SDL_TEST OFF"
        "SDL_DISABLE_INSTALL ON"
        "SDL_SHARED ON"
        "SDL_STATIC OFF"
)
if(SDL2_ADDED)
    message(STATUS "SDL2 will be built from source")
endif()

set(SDL2_TARGET SDL2::SDL2)
if(NOT TARGET SDL2::SDL2)
    if(TARGET SDL2)
        add_library(SDL2::SDL2 ALIAS SDL2)
    elseif(TARGET SDL2-static)
        add_library(SDL2::SDL2 ALIAS SDL2-static)
    else()
        message(FATAL_ERROR "SDL2 target not found after fetch")
    endif()
endif()

# SDL2_image for PNG loading
CPMAddPackage(
    NAME SDL2_image
    GITHUB_REPOSITORY libsdl-org/SDL_image
    GIT_TAG release-2.8.2
    OPTIONS
        "SDL2IMAGE_INSTALL OFF"
        "SDL2IMAGE_SAMPLES OFF"
        "SDL2IMAGE_BACKEND_STB OFF"
        "SDL2IMAGE_PNG ON"
        "SDL2IMAGE_JPG OFF"
        "SDL2IMAGE_TIF OFF"
        "SDL2IMAGE_WEBP OFF"
)
if(SDL2_image_ADDED)
    message(STATUS "SDL2_image will be built from source")
endif()

set(SDL2_IMAGE_TARGET SDL2_image::SDL2_image)
if(NOT TARGET SDL2_image::SDL2_image)
    if(TARGET SDL2_image)
        add_library(SDL2_image::SDL2_image ALIAS SDL2_image)
        set(SDL2_IMAGE_TARGET SDL2_image::SDL2_image)
    elseif(TARGET SDL2_image-static)
        add_library(SDL2_image::SDL2_image ALIAS SDL2_image-static)
        set(SDL2_IMAGE_TARGET SDL2_image::SDL2_image)
    else()
        message(FATAL_ERROR "SDL2_image target not found after fetch")
    endif()
endif()

# Threads
find_package(Threads REQUIRED)

# --------------------------------------------------
# Sources files for compilation
# --------------------------------------------------

# Server sources
file(GLOB_RECURSE SERVER_SOURCES 
    "server/src/*.cpp"
    "server/*.cpp"
    "server/inputshandling/*.cpp"
    "server/ecs/system/*.cpp"
)

set(SERVER_INCLUDE_DIRS
    "server/src/include"
    "server/ecs/components"
    "server/ecs/entities"
    "server/ecs/system"
    "server/inputshandling"
)

# Client sources
file(GLOB_RECURSE CLIENT_SOURCES 
    "client/src/**/*.cpp"
    "client/src/*.cpp"
    "client/ecs/system/*.cpp"
    "client/ecs/components/*.cpp"
    "client/ecs/entity/*.cpp"
)

set(CLIENT_INCLUDE_DIRS
    "client/src"
    "client/ecs"
    "client/ecs/components"
    "client/ecs/entity"
    "client/ecs/system"
)

# --------------------------------------------------
# Exécutables
# --------------------------------------------------

# Server
add_executable(r-type_server ${SERVER_SOURCES})
target_include_directories(r-type_server PRIVATE ${SERVER_INCLUDE_DIRS})
target_link_libraries(r-type_server PRIVATE Threads::Threads)

# Client
if(CLIENT_SOURCES)
    add_executable(r-type_client ${CLIENT_SOURCES})
    target_include_directories(r-type_client PRIVATE ${CLIENT_INCLUDE_DIRS})
    CPMAddPackage(
        NAME SDL2_ttf
        GITHUB_REPOSITORY libsdl-org/SDL_ttf
        GIT_TAG release-2.22.0
        OPTIONS
            "SDL2TTF_INSTALL OFF"
            "SDL2TTF_SAMPLES OFF"
    )
    if(SDL2_ttf_ADDED)
        message(STATUS "SDL2_ttf will be built from source")
    endif()
    set(SDL2_TTF_TARGET SDL2_ttf::SDL2_ttf)
    if(NOT TARGET SDL2_ttf::SDL2_ttf)
        if(TARGET SDL2_ttf)
            add_library(SDL2_ttf::SDL2_ttf ALIAS SDL2_ttf)
            set(SDL2_TTF_TARGET SDL2_ttf::SDL2_ttf)
        elseif(TARGET SDL2_ttf-static)
            add_library(SDL2_ttf::SDL2_ttf ALIAS SDL2_ttf-static)
            set(SDL2_TTF_TARGET SDL2_ttf::SDL2_ttf)
        else()
            message(FATAL_ERROR "SDL2_ttf target not found after fetch")
        endif()
    endif()

    CPMAddPackage(
        NAME SDL2_mixer
        GITHUB_REPOSITORY libsdl-org/SDL_mixer
        GIT_TAG release-2.8.0
        OPTIONS
            "SDL2MIXER_INSTALL OFF"
            "SDL2MIXER_SAMPLES OFF"
            "SDL2MIXER_MP3_DRMP3 ON"
            "SDL2MIXER_OPUS OFF"
            "SDL2MIXER_FLAC OFF"
            "SDL2MIXER_MOD OFF"
            "SDL2MIXER_MIDI OFF"
            "SDL2MIXER_WAVPACK OFF"
            "SDL2MIXER_DEPS_SHARED OFF"
            "SDL2MIXER_VENDORED ON"
    )
    if(SDL2_mixer_ADDED)
        message(STATUS "SDL2_mixer will be built from source")
    endif()
    set(SDL2_MIXER_TARGET SDL2_mixer::SDL2_mixer)
    if(NOT TARGET SDL2_mixer::SDL2_mixer)
        if(TARGET SDL2_mixer)
            add_library(SDL2_mixer::SDL2_mixer ALIAS SDL2_mixer)
            set(SDL2_MIXER_TARGET SDL2_mixer::SDL2_mixer)
        elseif(TARGET SDL2_mixer-static)
            add_library(SDL2_mixer::SDL2_mixer ALIAS SDL2_mixer-static)
            set(SDL2_MIXER_TARGET SDL2_mixer::SDL2_mixer)
        else()
            message(FATAL_ERROR "SDL2_mixer target not found after fetch")
        endif()
    endif()
    target_link_libraries(r-type_client PRIVATE ${SDL2_TARGET} ${SDL2_IMAGE_TARGET} ${SDL2_TTF_TARGET} ${SDL2_MIXER_TARGET} Threads::Threads)

    # Verify SQLite3
    option(FORCE_INTERNAL_SQLITE "Use internal SQLite amalgamation via SQLiteCpp" OFF)
    if (WIN32)
        set(FORCE_INTERNAL_SQLITE ON CACHE BOOL "Use internal SQLite amalgamation via SQLiteCpp" FORCE)
    endif()

    if (NOT FORCE_INTERNAL_SQLITE)
        find_package(SQLite3)
    endif()

    if (SQLite3_FOUND AND NOT FORCE_INTERNAL_SQLITE)
        message(STATUS "Using system-provided SQLite3: ${SQLite3_VERSION}")
        target_link_libraries(r-type_client PRIVATE SQLite::SQLite3)
        if (TARGET SQLite::SQLite3)
            add_custom_command(TARGET r-type_client POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SQLite::SQLite3>
                    $<TARGET_FILE_DIR:r-type_client>
            )
        endif()
    else()
        message(STATUS "Using embedded SQLite via SQLiteCpp (internal amalgamation)")
        CPMAddPackage(
            NAME SQLiteCpp
            GITHUB_REPOSITORY SRombauts/SQLiteCpp
            GIT_TAG 3.3.2
            OPTIONS
                "SQLITECPP_BUILD_EXAMPLES OFF"
                "SQLITECPP_BUILD_TESTS OFF"
                "SQLITECPP_INTERNAL_SQLITE ON"
                "BUILD_SHARED_LIBS OFF"
        )
        if (TARGET SQLiteCpp)
            target_link_libraries(r-type_client PRIVATE SQLiteCpp)
            if (TARGET sqlite3 AND NOT TARGET SQLite::SQLite3)
                add_library(SQLite::SQLite3 ALIAS sqlite3)
            endif()
        else()
            message(FATAL_ERROR "Failed to fetch/build SQLiteCpp with internal SQLite")
        endif()
    endif()

    if(WIN32 AND SDL2_ADDED)
        add_custom_command(TARGET r-type_client POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL2::SDL2>
                $<TARGET_FILE_DIR:r-type_client>
        )
    endif()
    set(RTYPE_TARGETS r-type_server r-type_client)
else()
    message(STATUS "No client sources found, building server only")
    set(RTYPE_TARGETS r-type_server)
endif()

# --------------------------------------------------
# Cross-platform options
# --------------------------------------------------
if(WIN32)
    message(STATUS "Configuring for Windows")
    foreach(tgt IN LISTS RTYPE_TARGETS)
        target_compile_definitions(${tgt} PRIVATE WINDOWS_BUILD _WIN32_WINNT=0x0601)
        target_link_libraries(${tgt} PRIVATE ws2_32)
    endforeach()
elseif(UNIX)
    message(STATUS "Configuring for Linux/Unix")
    foreach(tgt IN LISTS RTYPE_TARGETS)
        target_compile_options(${tgt} PRIVATE -Wall -Wextra -Wpedantic)
    endforeach()
endif()

# --------------------------------------------------
# Debug info
# --------------------------------------------------
message(STATUS "Server sources: ${SERVER_SOURCES}")
message(STATUS "Server include directories: ${SERVER_INCLUDE_DIRS}")
if(CLIENT_SOURCES)
    message(STATUS "Client sources: ${CLIENT_SOURCES}")
endif()
