cmake_minimum_required(VERSION 3.21)
project(mesh_maze VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}") # los programas y las pruebas, juntos

option(MESH_MAZE_BUILD_APP "Compila los programas (necesita SDL3, SDL3_ttf y OpenGL). Sin ellos quedan las reglas y las pruebas" ON)

if(MSVC)
	set(MESH_MAZE_WARNINGS /W4 /utf-8 /permissive-)
else()
	set(MESH_MAZE_WARNINGS -Wall -Wextra -Wpedantic)
endif()
get_filename_component(MESH_MAZE_MINGW_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY) # donde están sus DLL
include(cmake/parts.cmake)

if(MESH_MAZE_BUILD_APP)
	find_package(SDL3 CONFIG REQUIRED)
	find_package(SDL3_ttf CONFIG REQUIRED)
	find_package(OpenGL REQUIRED)
	if(WIN32)
		enable_language(RC) # los iconos
	endif()
endif()

# Cada parte es una biblioteca y solo conoce a las que tiene encima en esta lista. Los programas van al final.
add_subdirectory(src/core)
add_subdirectory(src/net)
if(MESH_MAZE_BUILD_APP)
	add_subdirectory(src/base)
endif()
add_subdirectory(src/render)
add_subdirectory(src/audio)
add_subdirectory(src/video)
if(MESH_MAZE_BUILD_APP)
	add_subdirectory(src/view)
endif()
add_subdirectory(src/editor)
if(MESH_MAZE_BUILD_APP)
	add_subdirectory(src/game)
	include(cmake/levels.cmake)
	include(cmake/package.cmake)
endif()

enable_testing()
add_subdirectory(tests)
