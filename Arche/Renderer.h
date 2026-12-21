#pragma once
#include <SDL.h>
#include <glm/vec2.hpp>
#include "Singleton.h"

namespace arche
{
	class Texture2D;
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
		void Render() const;
		void Destroy();

		// Everything is drawn relative to this position
		void SetCameraPosition(const glm::vec2& position) { m_cameraPosition = position; }

		void RenderTexture(const Texture2D& texture, float x, float y) const;
		void RenderTexture(const Texture2D& texture, float x, float y, float width, float height, const SDL_Rect* clip = nullptr, SDL_RendererFlip flip = SDL_FLIP_NONE) const;

		// Blends the color over what is already there, so its alpha matters
		void RenderRect(const SDL_Rect& rect, const SDL_Color& color) const;

		SDL_Renderer* GetSDLRenderer() const;

		const glm::ivec2& GetResolution() const { return m_resolution; }
		void ToggleFullscreen() const;

		const SDL_Color& GetBackgroundColor() const { return m_clearColor; }
		void SetBackgroundColor(const SDL_Color& color) { m_clearColor = color; }

	private:
		SDL_Point ToScreen(float x, float y) const;
	};
}

