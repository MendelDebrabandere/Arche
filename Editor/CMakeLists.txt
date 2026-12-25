# A library, so that every game can make an editor out of its own code. See Example/EditorMain.cpp.
add_library(ArcheEditor STATIC
	DetailsPanel.cpp
	EditHistory.cpp
	Editor.cpp
	Fields.cpp
	IconButton.cpp
	ImGuiLayer.cpp
	Labels.cpp
	OutlinerPanel.cpp
	Picking.cpp
	PlayMode.cpp
	SceneEditor.cpp
	SceneText.cpp
	ViewportPanel.cpp
)
add_library(Arche::Editor ALIAS ArcheEditor)

arche_set_options(ArcheEditor)
target_link_libraries(ArcheEditor PUBLIC Arche::Arche PRIVATE imgui)

# An editor is only for whoever has the source code, so it can use the font from there
target_compile_definitions(ArcheEditor PRIVATE ARCHE_EDITOR_FONT="${PROJECT_SOURCE_DIR}/3rdParty/Roboto/Roboto-Medium.ttf")
