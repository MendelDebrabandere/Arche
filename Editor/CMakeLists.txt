# A library, so that every game can make an editor out of its own code. See Example/EditorMain.cpp.
add_library(ArcheEditor STATIC
	Editor.cpp
	ImGuiLayer.cpp
	PlayMode.cpp
)
add_library(Arche::Editor ALIAS ArcheEditor)

arche_set_options(ArcheEditor)
target_link_libraries(ArcheEditor PUBLIC Arche::Arche PRIVATE imgui)
