#include "Editor/Editor.h"

#include <cctype>
#include <exception>
#include <filesystem>
#include <utility>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_internal.h> // For the first layout of the panels

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Input/InputManager.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Scene/ComponentRegistry.h"
#include "Editor/IconButton.h"
#include "Editor/SaveQuestion.h"

using namespace tyche;

namespace
{
	constexpr const char* g_CloseQuestion{ "Save Changes?" };
	constexpr const char* g_AddMenu{ "Add" };

	// The viewport above the files on the left, and the outliner above the details on the right. After that everyone can move them.
	void CreateLayout(ImGuiID dockSpace)
	{
		ImGui::DockBuilderAddNode(dockSpace, ImGuiDockNodeFlags_DockSpace);
		ImGui::DockBuilderSetNodeSize(dockSpace, ImGui::GetMainViewport()->WorkSize);

		ImGuiID left{};
		ImGuiID bottom{};
		ImGuiID viewport{};
		const ImGuiID right{ ImGui::DockBuilderSplitNode(dockSpace, ImGuiDir_Right, 0.25f, nullptr, &left) };
		const ImGuiID top{ ImGui::DockBuilderSplitNode(right, ImGuiDir_Up, 0.4f, nullptr, &bottom) };
		const ImGuiID files{ ImGui::DockBuilderSplitNode(left, ImGuiDir_Down, 0.28f, nullptr, &viewport) };
		ImGui::DockBuilderDockWindow(ViewportPanel::Name, viewport);
		ImGui::DockBuilderDockWindow(ContentBrowserPanel::Name, files);
		ImGui::DockBuilderDockWindow(OutlinerPanel::Name, top);
		ImGui::DockBuilderDockWindow(DetailsPanel::Name, bottom);
		ImGui::DockBuilderFinish(dockSpace);
	}

	// The script on the right of the viewport, and the blocks behind it. Only the first time, just like the rest.
	void AddStoryLayout(ImGuiID dockSpace)
	{
		const auto findSettings = [](const char* name) { return ImGui::FindWindowSettingsByID(ImHashStr(name)); };
		if (findSettings(ScriptPanel::Name) || ImGui::FindWindowByName(ScriptPanel::Name)) return;

		const ImGuiWindow* pViewport{ ImGui::FindWindowByName(ViewportPanel::Name) };
		const ImGuiWindowSettings* pSettings{ findSettings(ViewportPanel::Name) };
		const ImGuiID node{ pViewport ? pViewport->DockId : pSettings ? pSettings->DockId : 0 };
		const ImGuiDockNode* pNode{ ImGui::DockBuilderGetNode(node) };
		if (!pNode) return;

		// Before the first frame, a layout from the last time only knows what its size was
		if (pNode->Size.x <= 0.f)
			ImGui::DockBuilderSetNodeSize(node, pNode->SizeRef);

		ImGuiID left{};
		const ImGuiID right{ ImGui::DockBuilderSplitNode(node, ImGuiDir_Right, 0.4f, nullptr, &left) };
		ImGui::DockBuilderDockWindow(ViewportPanel::Name, left);
		ImGui::DockBuilderDockWindow(StoryPanel::Name, left);
		ImGui::DockBuilderDockWindow(ScriptPanel::Name, right);
		ImGui::DockBuilderFinish(dockSpace);
	}
}

Editor::Editor(const std::string& dataPath, const std::string& windowTitle, const glm::ivec2& resolution, const GameFactory& createGame, const std::string& scene)
	: m_Engine{ dataPath, windowTitle, resolution, Output::Texture }
	, m_ImGui{ m_Engine.GetWindow() }
	, m_PlayMode{ createGame }
	, m_Viewport{ resolution }
	, m_ContentBrowser{ std::filesystem::path{ scene }.parent_path().generic_string() }
	, m_Watcher{ dataPath }
	, m_GameResolution{ resolution }
{
	SDL_MaximizeWindow(m_Engine.GetWindow());
	InputManager::GetInstance().SetEnabled(false);
	ListenToWindow();
	m_Scene.Open(scene);
}

Editor::~Editor()
{
	InputManager::GetInstance().SetEventListener({});
	InputManager::GetInstance().SetEnabled(true);
}

void Editor::AddStory(const StorySettings& settings)
{
	m_pStory = std::make_unique<StoryEditor>(settings);
}

void Editor::SetShowingStory(bool isShowing)
{
	m_IsShowingStory = isShowing;
	m_IsFocusingStory = isShowing;
}

void Editor::ListenToWindow()
{
	InputManager::GetInstance().SetEventListener([this, windowId = SDL_GetWindowID(m_Engine.GetWindow())](const SDL_Event& event)
		{
			m_ImGui.ProcessEvent(event);

			// SDL only quits by itself once the last window is closed, and panels can have their own
			if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == windowId)
				Close();
		});
}

void Editor::Run()
{
	while (!m_IsClosed)
	{
		if (!m_Engine.BeginFrame())
		{
			// When the game quits by itself, that is only the end of playing
			if (m_PlayMode.IsPlaying())
				m_IsChangingMode = true;
			else
				Close();
		}
		if (m_IsChangingMode)
			ChangeMode();

		if (m_PlayMode.IsPlaying())
			UpdateGame();
		ReloadChangedFiles();
		RenderGame();

		m_ImGui.BeginFrame();
		ShowPanels();
		HandleShortcuts();
		// Everything that happens while someone holds a field or an object is one step to undo
		if (!ImGui::IsAnyItemActive())
		{
			m_Scene.EndStep();
			if (m_pStory)
				m_pStory->EndStep();
		}
		PlayStory();
		m_ImGui.EndFrame();
	}
}

void Editor::TogglePlay()
{
	// Not right away, because the panels are still showing the picture of this game
	m_IsChangingMode = true;
	ImGui::SetWindowFocus(ViewportPanel::Name); // So that the keys go to the game
}

void Editor::ChangeMode()
{
	m_IsChangingMode = false;
	const bool wasPlaying{ m_PlayMode.IsPlaying() };
	if (wasPlaying)
		StopPlaying();
	// Another line of the story starts the game again
	if (!wasPlaying || m_StoryStart)
		Play();
}

// Starts the game from the line that someone picked, once everything is saved, because the game reads the files
void Editor::PlayStory()
{
	if (!m_pStory) return;

	const std::optional<StoryPosition> start{ m_pStory->TakePlayRequest() };
	if (!start || !Save()) return;

	m_StoryStart = start;
	TogglePlay();
}

void Editor::Play()
{
	const std::optional<StoryPosition> start{ std::exchange(m_StoryStart, std::nullopt) };

	Renderer::GetInstance().SetScreen(m_GameResolution, 1); // A game can place things with this when it starts
	m_Scene.SetLocked(true);
	try
	{
		if (start)
			m_PlayMode.Play([this, &start] { return m_pStory->GetSettings().CreateGame(*start); });
		else
			m_PlayMode.Play(m_Scene.GetFile());
	}
	catch (const std::exception& error)
	{
		StopPlaying();
		m_Scene.ShowError(std::string{ "The game can't start: " } + error.what());
	}
}

void Editor::UpdateGame()
{
	// A mistake in the game may not take what isn't saved along
	try
	{
		m_Engine.Update();
	}
	catch (const std::exception& error)
	{
		StopPlaying();
		m_Scene.ShowError(std::string{ "The game stopped: " } + error.what());
	}
}

void Editor::StopPlaying()
{
	m_PlayMode.Stop();
	m_Scene.Reopen();
	m_Scene.SetLocked(false);
	m_IsFocusingStory = m_IsShowingStory;
}

// Whoever changed them: a tab in here, or another program
void Editor::ReloadChangedFiles()
{
	for (const std::string& file : m_Watcher.GetChanges(ImGui::GetIO().DeltaTime))
	{
		try
		{
			ResourceManager::GetInstance().Reload(file);
			m_ContentBrowser.Forget(file);
			m_Documents.Reload(file);
			if (m_pStory)
				m_pStory->Reload(file);
		}
		catch (const std::exception& error)
		{
			m_Scene.ShowError(error.what());
		}

		// A scene can also use other files, such as a tile map
		if (GetFileKind(file) != FileKind::Image && !m_PlayMode.IsPlaying())
			m_Scene.Reopen();
	}
}

// Everything at once, so that there is never a file that someone forgot
bool Editor::Save()
{
	try
	{
		m_Documents.Save();
		if (m_pStory)
			m_pStory->Save();
	}
	catch (const std::exception& error)
	{
		m_Scene.ShowError(error.what());
		return false;
	}
	return m_Scene.Save();
}

bool Editor::HasUnsavedChanges() const
{
	return m_Scene.HasUnsavedChanges() || m_Documents.HasUnsavedChanges() || (m_pStory && m_pStory->HasUnsavedChanges());
}

void Editor::Close()
{
	if (HasUnsavedChanges())
		m_IsAskingToSave = true;
	else
		m_IsClosed = true;
}

void Editor::RenderGame()
{
	m_Viewport.PrepareView(m_PlayMode.IsPlaying());
	m_Engine.Render();
}

void Editor::ShowPanels()
{
	ShowMenuBar();
	ShowToolbar();
	ShowStatusBar();

	const ImGuiID dockSpace{ ImGui::GetID("Panels") };
	if (!ImGui::DockBuilderGetNode(dockSpace))
		CreateLayout(dockSpace);
	if (m_IsShowingStory)
		AddStoryLayout(dockSpace);
	ImGui::DockSpaceOverViewport(dockSpace);

	m_Viewport.Show(m_Scene);
	if (m_IsShowingStory)
		ShowStoryPanels();
	else
		ShowScenePanels();
	try
	{
		m_Documents.Show();
	}
	catch (const std::exception& error)
	{
		m_Scene.ShowError(error.what());
	}
	ShowCloseQuestion();

	// Typing in another panel may not make someone walk in the game
	InputManager::GetInstance().SetEnabled(m_PlayMode.IsPlaying() && m_Viewport.IsFocused());
}

void Editor::ShowScenePanels()
{
	m_Outliner.Show(m_Scene);
	m_Details.Show(m_Scene);
	m_ContentBrowser.Show(m_Scene, m_Documents);
}

// The panels for the scene make room for these
void Editor::ShowStoryPanels()
{
	m_StoryPanel.Show(*m_pStory);
	m_Script.Show(*m_pStory, m_Documents);
	if (std::exchange(m_IsFocusingStory, false))
		ImGui::SetWindowFocus(StoryPanel::Name);
}

void Editor::ShowMenuBar()
{
	if (!ImGui::BeginMainMenuBar()) return;

	if (ImGui::BeginMenu("File"))
	{
		if (ImGui::MenuItem("Save", "Ctrl+S"))
			Save();
		ImGui::Separator();
		if (ImGui::MenuItem("Exit"))
			Close();
		ImGui::EndMenu();
	}
	if (ImGui::BeginMenu("Edit"))
	{
		if (ImGui::MenuItem("Undo", "Ctrl+Z", false, m_IsShowingStory ? m_pStory->CanUndo() : m_Scene.CanUndo()))
			m_IsShowingStory ? m_pStory->Undo() : m_Scene.Undo();
		if (ImGui::MenuItem("Redo", "Ctrl+Y", false, m_IsShowingStory ? m_pStory->CanRedo() : m_Scene.CanRedo()))
			m_IsShowingStory ? m_pStory->Redo() : m_Scene.Redo();
		ImGui::Separator();
		if (ImGui::MenuItem("Duplicate", "Ctrl+D", false, !m_IsShowingStory && m_Scene.CanChangeSelected()))
			m_Scene.Duplicate();
		if (ImGui::MenuItem("Delete", "Delete", false, !m_IsShowingStory && m_Scene.CanChangeSelected()))
			m_Scene.Delete();
		ImGui::EndMenu();
	}
	ImGui::EndMainMenuBar();
}

void Editor::ShowToolbar()
{
	constexpr ImGuiWindowFlags flags{ ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar };
	const float height{ ImGui::GetFontSize() * 1.8f + ImGui::GetStyle().WindowPadding.y * 2.f };
	if (ImGui::BeginViewportSideBar("##Toolbar", ImGui::GetMainViewport(), ImGuiDir_Up, height, flags))
	{
		const bool isPlaying{ m_PlayMode.IsPlaying() };
		const float gap{ ImGui::GetFontSize() };
		if (ShowIconButton(Icon::Save, "Save (Ctrl+S)", HasUnsavedChanges()))
			Save();

		ImGui::SameLine();
		if (ShowIconButton(Icon::Add, "Add an object", !isPlaying))
			ImGui::OpenPopup(g_AddMenu);
		ShowAddMenu();

		using Tool = ViewportPanel::Tool;
		ImGui::SameLine(0.f, gap);
		if (ShowIconButton(Icon::Select, "Select objects (Q)", !isPlaying, m_Viewport.GetTool() == Tool::Select))
			m_Viewport.SetTool(Tool::Select);
		ImGui::SameLine();
		if (ShowIconButton(Icon::Move, "Select and move objects (W)", !isPlaying, m_Viewport.GetTool() == Tool::Move))
			m_Viewport.SetTool(Tool::Move);
		ImGui::SameLine();
		if (ShowIconButton(Icon::ShowAll, "Show the whole place (Home)", !isPlaying))
			m_Viewport.ShowAll();

		ImGui::SameLine(0.f, gap);
		if (ShowIconButton(Icon::Play, "Play (Alt+P)", !isPlaying))
			TogglePlay();
		ImGui::SameLine();
		if (ShowIconButton(Icon::Stop, "Stop (Alt+P)", isPlaying))
			TogglePlay();

		if (m_pStory)
		{
			ImGui::SameLine(0.f, gap);
			if (ShowIconButton(Icon::Story, "Write the story, or go back to the scene", true, m_IsShowingStory))
				SetShowingStory(!m_IsShowingStory);
		}
	}
	ImGui::End();
}

void Editor::ShowAddMenu()
{
	if (!ImGui::BeginPopup(g_AddMenu)) return;

	// Only a place with a name, for the code of the game to find
	if (ImGui::MenuItem("Marker"))
		m_Scene.Add("marker", "", {}, m_Viewport.GetCenter());
	ImGui::Separator();

	// Each of them starts with one component, and the Details panel has the rest
	ImGui::TextDisabled("Object with");
	for (const auto& [component, create] : ComponentRegistry::GetInstance().GetAll())
	{
		if (!ImGui::MenuItem(component.c_str())) continue;

		std::string name{ component };
		name.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(name.front())));
		m_Scene.Add(name, component, {}, m_Viewport.GetCenter());
	}
	ImGui::EndPopup();
}

void Editor::ShowStatusBar() const
{
	const float height{ ImGui::GetFrameHeight() + ImGui::GetStyle().WindowPadding.y };
	if (ImGui::BeginViewportSideBar("##StatusBar", ImGui::GetMainViewport(), ImGuiDir_Down, height, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar))
	{
		constexpr ImVec4 red{ 1.f, 0.4f, 0.35f, 1.f };
		ImGui::TextColored(red, "%s", m_Scene.GetMessage().c_str());

		const char* pState{ HasUnsavedChanges() ? "Unsaved Changes" : "All Saved" };
		ImGui::SameLine(ImGui::GetWindowWidth() - ImGui::CalcTextSize(pState).x - ImGui::GetFontSize());
		ImGui::TextUnformatted(pState);
	}
	ImGui::End();
}

void Editor::ShowCloseQuestion()
{
	if (m_IsAskingToSave)
		ImGui::OpenPopup(g_CloseQuestion);
	m_IsAskingToSave = false;

	// When saving fails, the status bar says why
	const SaveAnswer answer{ ShowSaveQuestion(g_CloseQuestion, "Some changes aren't saved yet.") };
	if (answer == SaveAnswer::DontSave || (answer == SaveAnswer::Save && Save()))
		m_IsClosed = true;
}

void Editor::HandleShortcuts()
{
	constexpr ImGuiInputFlags everywhere{ ImGuiInputFlags_RouteGlobal };
	if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, everywhere))
		Save();
	if (ImGui::Shortcut(ImGuiMod_Alt | ImGuiKey_P, everywhere))
		TogglePlay();

	if (m_IsShowingStory)
	{
		HandleStoryShortcuts();
		return;
	}

	// The rest is for the scene, and someone who is typing means the text
	if (m_Documents.IsFocused() || ImGui::GetIO().WantTextInput) return;

	if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, everywhere | ImGuiInputFlags_Repeat))
		m_Scene.Undo();
	if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, everywhere | ImGuiInputFlags_Repeat))
		m_Scene.Redo();
	if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_D, everywhere))
		m_Scene.Duplicate();
	if (ImGui::Shortcut(ImGuiKey_Delete, everywhere))
		m_Scene.Delete();
}

void Editor::HandleStoryShortcuts()
{
	// Not in the game, and not for a file in a tab
	if (!m_StoryPanel.IsFocused() && !m_Script.IsFocused()) return;

	// These also work while someone is typing in the script
	constexpr ImGuiInputFlags whileTyping{ ImGuiInputFlags_RouteGlobal | ImGuiInputFlags_RouteOverActive };
	if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, whileTyping | ImGuiInputFlags_Repeat))
		m_pStory->Undo();
	if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, whileTyping | ImGuiInputFlags_Repeat))
		m_pStory->Redo();
	if (const auto pSection{ m_pStory->GetSection() }; pSection && ImGui::Shortcut(ImGuiKey_F5, whileTyping))
		m_pStory->PlayFrom(m_pStory->GetSelected().value_or(pSection->Start + 1));
}
