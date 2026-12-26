#pragma once
#include <string>
#include <glm/vec2.hpp>

#include "Tyche/Tyche.h"
#include "Tyche/Core/FileWatcher.h"
#include "Editor/ContentBrowserPanel.h"
#include "Editor/DetailsPanel.h"
#include "Editor/DocumentTabs.h"
#include "Editor/ImGuiLayer.h"
#include "Editor/OutlinerPanel.h"
#include "Editor/PlayMode.h"
#include "Editor/SceneEditor.h"
#include "Editor/ViewportPanel.h"

namespace tyche
{
	/**
	 * Runs a game inside a panel, with tools around it that change its scenes. It is a program of its own, next to the game:
	 * both use the same code of the game, and the game never has the editor in it.
	 */
	class Editor final
	{
	public:
		// The same as for the engine, plus a function that makes the game, and the scene to open first
		Editor(const std::string& dataPath, const std::string& windowTitle, const glm::ivec2& resolution, const GameFactory& createGame, const std::string& scene);
		~Editor();

		Editor(const Editor& other) = delete;
		Editor(Editor&& other) = delete;
		Editor& operator=(const Editor& other) = delete;
		Editor& operator=(Editor&& other) = delete;

		void Run();

	private:
		void ListenToWindow();
		void TogglePlay();
		void ChangeMode();
		void UpdateGame();
		void StopPlaying();
		void ReloadChangedFiles();
		void Close();
		bool HasUnsavedChanges() const { return m_Scene.HasUnsavedChanges() || m_Documents.HasUnsavedChanges(); }
		bool Save();
		void RenderGame();

		void ShowPanels();
		void ShowMenuBar();
		void ShowToolbar();
		void ShowAddMenu();
		void ShowStatusBar() const;
		void ShowCloseQuestion();
		void HandleShortcuts();

		// In this order, because each one needs those before it until the end
		Tyche m_Engine;
		ImGuiLayer m_ImGui;
		SceneEditor m_Scene{};
		PlayMode m_PlayMode;

		ViewportPanel m_Viewport;
		OutlinerPanel m_Outliner{};
		DetailsPanel m_Details{};
		ContentBrowserPanel m_ContentBrowser{};
		DocumentTabs m_Documents{};
		FileWatcher m_Watcher;

		glm::ivec2 m_GameResolution{};
		bool m_IsChangingMode{};
		bool m_IsAskingToSave{};
		bool m_IsClosed{};
	};
}
