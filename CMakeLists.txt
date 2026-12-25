cmake_minimum_required(VERSION 3.30)
project(Arche LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT MSVC)
	message(FATAL_ERROR "Arche needs the compiler of Visual Studio. In CLion, use one of the presets, such as x64-debug.")
endif()

include(cmake/ArcheProgram.cmake)
add_subdirectory(3rdParty)
add_subdirectory(Arche)

# A game that uses the engine only gets the editor when it asks for it
option(ARCHE_EDITOR "Build the library that a game can make its own editor with" ${PROJECT_IS_TOP_LEVEL})
if(ARCHE_EDITOR)
	add_subdirectory(3rdParty/imgui)
	add_subdirectory(Editor)
endif()

# A game that uses the engine doesn't need these
if(PROJECT_IS_TOP_LEVEL)
	enable_testing()
	add_subdirectory(Example)
	add_subdirectory(Tests)
endif()
