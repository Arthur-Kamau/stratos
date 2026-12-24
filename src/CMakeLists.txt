cmake_minimum_required(VERSION 3.20)
project(stratos C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add include directories
include_directories(include libs/sqlite /usr/include/postgresql)

# The GUI needs SDL2, SDL2_ttf and SDL2_image. Without their development files the
# interpreter is built without the GUI: gui functions then fail when called.
find_package(PkgConfig)
if(PkgConfig_FOUND)
    pkg_check_modules(SDL2 sdl2)
    pkg_check_modules(SDL2_TTF SDL2_ttf)
    pkg_check_modules(SDL2_IMAGE SDL2_image)
endif()

if(SDL2_FOUND AND SDL2_TTF_FOUND AND SDL2_IMAGE_FOUND)
    include_directories(${SDL2_INCLUDE_DIRS} ${SDL2_TTF_INCLUDE_DIRS} ${SDL2_IMAGE_INCLUDE_DIRS})
    set(STRATOS_GUI_LIBRARIES ${SDL2_LIBRARIES} ${SDL2_TTF_LIBRARIES} ${SDL2_IMAGE_LIBRARIES})
else()
    message(STATUS "SDL2, SDL2_ttf or SDL2_image development files not found: building without GUI support")
    add_compile_definitions(STRATOS_NO_GUI)
    set(STRATOS_GUI_LIBRARIES "")
endif()

# Gather source files (the files under src/runtime/gui compile to nothing with
# STRATOS_NO_GUI). AsyncRuntime.cpp is not part of the build (see build.sh).
file(GLOB_RECURSE SOURCES "src/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/runtime/AsyncRuntime\\.cpp$")

add_executable(stratos ${SOURCES} libs/sqlite/sqlite3.c)

target_link_libraries(stratos
    ${STRATOS_GUI_LIBRARIES}
    pthread dl ssl crypto pq mysqlclient hiredis
)
