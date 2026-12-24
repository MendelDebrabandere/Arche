# The libraries are already built, for x64 and x86

foreach(library IN ITEMS SDL3 SDL3_image SDL3_mixer SDL3_ttf)
	find_package(${library} CONFIG GLOBAL REQUIRED PATHS ${CMAKE_CURRENT_SOURCE_DIR}/${library} NO_DEFAULT_PATH)
endforeach()

add_library(glm INTERFACE)
target_include_directories(glm SYSTEM INTERFACE glm)
