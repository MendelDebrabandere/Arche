# The libraries are already built, for x64 and x86

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
	set(architecture x64)
else()
	set(architecture x86)
endif()

foreach(library IN ITEMS SDL2 SDL2_image SDL2_mixer SDL2_ttf)
	set(folder ${CMAKE_CURRENT_SOURCE_DIR}/${library})
	add_library(${library} SHARED IMPORTED GLOBAL)
	set_target_properties(${library} PROPERTIES
		IMPORTED_LOCATION ${folder}/lib/${architecture}/${library}.dll
		IMPORTED_IMPLIB ${folder}/lib/${architecture}/${library}.lib
		INTERFACE_INCLUDE_DIRECTORIES ${folder}/include
	)
endforeach()

add_library(glm INTERFACE)
target_include_directories(glm SYSTEM INTERFACE glm)
