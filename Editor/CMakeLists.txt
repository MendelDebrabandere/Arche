# A library, so that every game can make an editor out of its own code. See Example/EditorMain.cpp.
add_library(TycheEditor STATIC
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
	SceneCommands.cpp
	SceneEditor.cpp
	SceneText.cpp
	ViewportPanel.cpp
)
add_library(Tyche::Editor ALIAS TycheEditor)

tyche_set_options(TycheEditor)
target_link_libraries(TycheEditor PUBLIC Tyche::Tyche PRIVATE imgui)

# An editor is only for whoever has the source code, so it can use the font from there
target_compile_definitions(TycheEditor PRIVATE TYCHE_EDITOR_FONT="${PROJECT_SOURCE_DIR}/3rdParty/Roboto/Roboto-Medium.ttf")
