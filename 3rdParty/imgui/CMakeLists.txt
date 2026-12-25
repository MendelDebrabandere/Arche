# Version 1.93.1 with docking. Only the editor uses it, so a finished game doesn't have it.
add_library(imgui STATIC
	imgui.cpp
	imgui_demo.cpp
	imgui_draw.cpp
	imgui_tables.cpp
	imgui_widgets.cpp
	backends/imgui_impl_sdl3.cpp
	backends/imgui_impl_sdlgpu3.cpp
)

target_compile_definitions(imgui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS)
target_include_directories(imgui SYSTEM PUBLIC . backends)
target_link_libraries(imgui PUBLIC SDL3::SDL3)
