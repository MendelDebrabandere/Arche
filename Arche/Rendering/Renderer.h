#pragma once
#include <SDL.h>
#include <glm/vec2.hpp>
#include "Arche/Core/Singleton.h"

namespace arche
{
	class Texture2D;

	struct TextureStyle
	{
		SDL_Color Tint{ 255, 255, 255, 255 }; // Its alpha makes the texture see-through
		float Scale{ 1.f };
		SDL_RendererFlip Flip{ SDL_FLIP_NONE };
	};

	/**
	 * Simple RAII wrapper for the SDL renderer
	 */
	class Renderer final : public Singleton<Renderer>
	{
		SDL_Renderer* m_renderer{};
		SDL_Window* m_window{};
		SDL_Color m_clearColor{};
		glm::ivec2 m_resolution{};
		glm::vec2 m_cameraPosition{};

	public:
		void Init(SDL_Window* window, const glm::ivec2& resolution);

		// Every frame starts with an empty screen, and shows up once everything is drawn
		void Clear() const;
		void Present() const;

		void Destroy();

		// Everything is drawn relative to this position
		void SetCameraPosition(const glm::vec2& position) { m_cameraPosition = position; }

		void RenderTexture(const Texture2D& texture, const glm::vec2& position, const TextureStyle& style = {}) const;
		// Draws only this part of the texture
		void RenderTexture(const Texture2D& texture, const glm::vec2& position, const SDL_Rect& source, const TextureStyle& style = {}) const;

		// Blends the color over what is already there, so its alpha matters
		void RenderRect(const SDL_Rect& rect, const SDL_Color& color) const;
		void RenderLine(const glm::ivec2& start, const glm::ivec2& end, const SDL_Color& color) const;

		SDL_Renderer* GetSDLRenderer() const { return m_renderer; }

		const glm::ivec2& GetResolution() const { return m_resolution; }
		void SetFullscreen(bool isFullscreen) const;

		const SDL_Color& GetBackgroundColor() const { return m_clearColor; }
		void SetBackgroundColor(const SDL_Color& color) { m_clearColor = color; }

	private:
		SDL_Point ToScreen(const glm::vec2& position) const;
	};
}

