#pragma once
#include <memory>
#include <optional>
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
#include "Editor/ScriptPanel.h"
#include "Editor/StoryEditor.h"
#include "Editor/StoryPanel.h"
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

		// A mode for the conversations of the game, with a button to go there and back
		void AddStory(const StorySettings& settings);
		void SetShowingStory(bool isShowing);

		void Run();

	private:
		void ListenToWindow();
		void TogglePlay();
		void ChangeMode();
		void Play();
		void PlayStory();
		void UpdateGame();
		void StopPlaying();
		void ReloadChangedFiles();
		void Close();
		bool HasUnsavedChanges() const;
		bool Save();
		void RenderGame();

		void ShowPanels();
		void ShowScenePanels();
		void ShowStoryPanels();
		void ShowMenuBar();
		void ShowToolbar();
		void ShowAddMenu();
		void ShowStatusBar() const;
		void ShowCloseQuestion();
		void HandleShortcuts();
		void HandleStoryShortcuts();

		// In this order, because each one needs those before it until the end
		Tyche m_Engine;
		ImGuiLayer m_ImGui;
		SceneEditor m_Scene{};
		PlayMode m_PlayMode;

		ViewportPanel m_Viewport;
		OutlinerPanel m_Outliner{};
		DetailsPanel m_Details{};
		ContentBrowserPanel m_ContentBrowser;
		DocumentTabs m_Documents{};
		FileWatcher m_Watcher;

		// Only for a game with conversations
		std::unique_ptr<StoryEditor> m_pStory{};
		StoryPanel m_StoryPanel{};
		ScriptPanel m_Script{};
		bool m_IsShowingStory{};
		bool m_IsFocusingStory{}; // Brings the blocks to the front
		std::optional<StoryPosition> m_StoryStart{}; // Where the game starts next, instead of in the scene

		glm::ivec2 m_GameResolution{};
		bool m_IsChangingMode{};
		bool m_IsAskingToSave{};
		bool m_IsClosed{};
	};
}
