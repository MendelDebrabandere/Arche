# How the engine, and every program that uses it, is built. A game can use these too.

option(ARCHE_ASAN "Find invalid memory use with AddressSanitizer" OFF)

# Strict warnings, and debug information in every configuration
function(arche_set_options target)
	target_compile_options(${target} PRIVATE /W4 /WX /permissive- /sdl $<$<BOOL:${ARCHE_ASAN}>:/fsanitize=address>)
	set_target_properties(${target} PROPERTIES
		MSVC_DEBUG_INFORMATION_FORMAT Embedded
		INTERPROCEDURAL_OPTIMIZATION_RELEASE ON
	)
endfunction()

# A program that uses the engine, and can start from its own folder
function(arche_add_program target)
	add_executable(${target} ${ARGN})
	arche_set_options(${target})
	target_link_libraries(${target} PRIVATE Arche::Arche)

	target_link_options(${target} PRIVATE
		/ENTRY:mainCRTStartup # Lets a program without a console start in main as well
		$<$<CONFIG:Release>:/DEBUG /OPT:REF /OPT:ICF>
		$<$<BOOL:${ARCHE_ASAN}>:/INCREMENTAL:NO>
	)

	add_custom_command(TARGET ${target} POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy -t $<TARGET_FILE_DIR:${target}> $<TARGET_RUNTIME_DLLS:${target}>
		COMMAND_EXPAND_LISTS
		VERBATIM
	)
	if(ARCHE_ASAN)
		cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH compiler_folder)
		add_custom_command(TARGET ${target} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different ${compiler_folder}/clang_rt.asan_dynamic-x86_64.dll $<TARGET_FILE_DIR:${target}>
			VERBATIM
		)
	endif()
endfunction()
