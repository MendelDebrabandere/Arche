# The game is a library, because two programs use it: the game itself, and its editor
add_library(ExampleGame STATIC
	BatteryComponent.cpp
	BatteryCounterComponent.cpp
	Cellar.cpp
	Controls.cpp
	ExampleGame.cpp
	Garden.cpp
	InteractionComponent.cpp
	LiveReloadComponent.cpp
	PlatformerComponent.cpp
	TransitionComponent.cpp
)
arche_set_options(ExampleGame)
target_link_libraries(ExampleGame PUBLIC Arche::Arche)

arche_add_program(Example Main.cpp)
target_link_libraries(Example PRIVATE ExampleGame)

arche_add_program(ExampleEditor EditorMain.cpp)
target_link_libraries(ExampleEditor PRIVATE ExampleGame Arche::Editor)
# The editor changes the files in the source code. The copies next to the programs get those changes with the next build.
target_compile_definitions(ExampleEditor PRIVATE EXAMPLE_DATA="${CMAKE_CURRENT_SOURCE_DIR}/Data/")

# Both programs look for the data next to them
file(GLOB_RECURSE data CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} Data/*)
foreach(file IN LISTS data)
	add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${file}
		COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/${file} ${CMAKE_CURRENT_BINARY_DIR}/${file}
		DEPENDS ${file}
		VERBATIM
	)
endforeach()
add_custom_target(ExampleData DEPENDS ${data})
add_dependencies(ExampleGame ExampleData)
