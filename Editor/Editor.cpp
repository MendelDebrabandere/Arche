#include "Editor/Editor.h"

#include <algorithm>
#include <cmath>
#include <SDL3/SDL.h>
#include <imgui.h>

#include "Arche/Input/InputManager.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/Scene.h"
#include "Arche/Scene/SceneManager.h"

using namespace arche;

namespace
{
	constexpr const char* g_GamePanel{ "Game" };
}

Editor::Editor(const std::string& dataPath, const std::string& windowTitle, const glm::ivec2& resolution, const GameFactory& createGame)
	: m_Engine{ dataPath, windowTitle, resolution, Output::Texture }
	, m_ImGui{ m_Engine.GetWindow() }
	, m_PlayMode{ createGame }
	, m_Resolution{ resolution }
{
	SDL_MaximizeWindow(m_Engine.GetWindow());
	InputManager::GetInstance().SetEnabled(false);
	ListenToWindow();
}

Editor::~Editor()
{
	InputManager::GetInstance().SetEventListener({});
	InputManager::GetInstance().SetEnabled(true);
}

void Editor::ListenToWindow()
{
	InputManager::GetInstance().SetEventListener([this, windowId = SDL_GetWindowID(m_Engine.GetWindow())](const SDL_Event& event)
		{
			m_ImGui.ProcessEvent(event);

			// SDL only quits by itself once the last window is closed, and panels can have their own
			if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == windowId)
				m_IsClosed = true;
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
				m_PlayMode.Stop();
			else
				m_IsClosed = true;
		}

		if (m_PlayMode.IsPlaying())
			m_Engine.Update();
		RenderGame();

		m_ImGui.BeginFrame();
		ShowPanels();
		m_ImGui.EndFrame();
	}
}

void Editor::RenderGame() const
{
	// A black fade or a menu would cover the place while someone works on it
	if (Scene* pScene{ SceneManager::GetInstance().GetActiveScene() })
		pScene->SetInterfaceVisible(m_PlayMode.IsPlaying());

	Renderer::GetInstance().SetScreenScale(m_GameScale);
	m_Engine.Render();
}

void Editor::ShowPanels()
{
	ShowMenuBar();

	const ImGuiID dockSpace{ ImGui::DockSpaceOverViewport() };
	ImGui::SetNextWindowDockID(dockSpace, ImGuiCond_FirstUseEver);
	ShowGame();
}

void Editor::ShowMenuBar()
{
	if (!ImGui::BeginMainMenuBar()) return;

	if (m_PlayMode.IsPlaying())
	{
		if (ImGui::Button("Stop"))
			m_PlayMode.Stop();
	}
	else if (ImGui::Button("Play"))
	{
		m_PlayMode.Play();
		ImGui::SetWindowFocus(g_GamePanel); // So that the keys go to the game right away
	}

	ImGui::EndMainMenuBar();
}

void Editor::ShowGame()
{
	const bool isVisible{ ImGui::Begin(g_GamePanel) };

	// Typing in another panel may not make someone walk in the game
	InputManager::GetInstance().SetEnabled(m_PlayMode.IsPlaying() && ImGui::IsWindowFocused());

	if (isVisible)
	{
		// Only whole times larger, just like in a window, and in the middle
		const ImVec2 room{ ImGui::GetContentRegionAvail() };
		const glm::vec2 resolution{ m_Resolution };
		m_GameScale = std::max(1, static_cast<int>(std::min(room.x / resolution.x, room.y / resolution.y)));
		const glm::vec2 size{ m_Resolution * m_GameScale };
		const ImVec2 corner{ ImGui::GetCursorPos() };
		ImGui::SetCursorPos({ corner.x + std::max(0.f, std::floor((room.x - size.x) / 2.f)), corner.y + std::max(0.f, std::floor((room.y - size.y) / 2.f)) });

		ImGuiLayer::ShowPixelArt(Renderer::GetInstance().GetScreen(), size);
	}
	ImGui::End();
}
