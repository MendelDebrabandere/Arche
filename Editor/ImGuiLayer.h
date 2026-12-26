#pragma once
#include <string>
#include <glm/vec2.hpp>

#include "Tyche/Core/Rect.h"

struct ImFont;
struct SDL_GPUDevice;
struct SDL_Texture;
struct SDL_Window;
union SDL_Event;

namespace tyche
{
	/**
	 * Simple RAII wrapper for Dear ImGui, which draws the panels of the editor.
	 * It uses the same connection to the graphics card as the engine, so it can show what the engine drew without copying it.
	 */
	class ImGuiLayer final
	{
	public:
		explicit ImGuiLayer(SDL_Window* pWindow);
		~ImGuiLayer();

		ImGuiLayer(const ImGuiLayer& other) = delete;
		ImGuiLayer(ImGuiLayer&& other) = delete;
		ImGuiLayer& operator=(const ImGuiLayer& other) = delete;
		ImGuiLayer& operator=(ImGuiLayer&& other) = delete;

		void ProcessEvent(const SDL_Event& event) const;

		// Panels can be made between these two, and show up at the end
		void BeginFrame() const;
		void EndFrame() const;

		// Every pixel stays a sharp square when the size is a whole number of times larger. Otherwise the edges are a little soft,
		// because some pixels would be wider than others.
		static void ShowPixelArt(SDL_Texture* pTexture, const glm::vec2& position, const glm::vec2& size);
		// Only this part of the picture
		static void ShowPixelArt(SDL_Texture* pTexture, const Rect& part, const glm::vec2& position, const glm::vec2& size);

		// Every letter is as wide, which makes files easier to read
		static ImFont* GetCodeFont();

	private:
		void Render() const;

		SDL_Window* m_pWindow{};
		SDL_GPUDevice* m_pDevice{};
		std::string m_LayoutFile{}; // Where every panel was the last time
	};
}
