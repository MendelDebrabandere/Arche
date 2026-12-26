# A library, so that every game can make an editor out of its own code. See Example/EditorMain.cpp.
add_library(TycheEditor STATIC
	ContentBrowserPanel.cpp
	DetailsPanel.cpp
	DialogueText.cpp
	DocumentTabs.cpp
	EditHistory.cpp
	Editor.cpp
	Fields.cpp
	FileKind.cpp
	IconButton.cpp
	ImageDocument.cpp
	ImGuiLayer.cpp
	Labels.cpp
	OutlinerPanel.cpp
	Picking.cpp
	PlayMode.cpp
	SaveQuestion.cpp
	SceneCommands.cpp
	SceneEditor.cpp
	SceneText.cpp
	ScriptPanel.cpp
	SoundDocument.cpp
	StoryEditor.cpp
	StoryGraph.cpp
	StoryPanel.cpp
	StyledTextView.cpp
	StyleTags.cpp
	TextDocument.cpp
	TextFile.cpp
	ViewportPanel.cpp
	Zoom.cpp
)
add_library(Tyche::Editor ALIAS TycheEditor)

tyche_set_options(TycheEditor)
target_link_libraries(TycheEditor PUBLIC Tyche::Tyche PRIVATE imgui)

# An icon has to be in the program itself, so every editor builds this along
target_sources(TycheEditor INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Icon.rc)

# An editor is only for whoever has the source code, so it can use the font from there
target_compile_definitions(TycheEditor PRIVATE TYCHE_EDITOR_FONT="${PROJECT_SOURCE_DIR}/3rdParty/Roboto/Roboto-Medium.ttf")
