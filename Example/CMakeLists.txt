arche_add_program(Example
	BatteryComponent.cpp
	BatteryCounterComponent.cpp
	Cellar.cpp
	Controls.cpp
	Garden.cpp
	InteractionComponent.cpp
	LiveReloadComponent.cpp
	Main.cpp
	PlatformerComponent.cpp
	TransitionComponent.cpp
)

# The example looks for its data next to the program
file(GLOB_RECURSE data CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} Data/*)
foreach(file IN LISTS data)
	add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${file}
		COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/${file} ${CMAKE_CURRENT_BINARY_DIR}/${file}
		DEPENDS ${file}
		VERBATIM
	)
endforeach()
add_custom_target(ExampleData DEPENDS ${data})
add_dependencies(Example ExampleData)
