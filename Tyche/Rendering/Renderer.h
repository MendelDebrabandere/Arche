#pragma once
#include <cstdint>
#include <vector>
#include <glm/vec2.hpp>

#include "Tyche/Core/Rect.h"
#include "Tyche/Core/Singleton.h"
#include "Tyche/Rendering/Color.h"

struct SDL_Renderer;
struct SDL_Texture;
struct SDL_Window;

namespace tyche
{
	class Texture2D;

	struct TextureStyle
	{
		Color Tint{ 255, 255, 255, 255 }; // Its alpha makes the texture see-through
		float Scale{ 1.f };
		float Width{ 1.f }; // Less than 1 is narrower, but still in the same place. This is how a card turns around.
		bool IsFlipped{}; // Left and right change places
	};

	/**
	 * Simple RAII wrapper for the SDL renderer
	 */
	class Renderer final : public Singleton<Renderer>
	{
		SDL_Renderer* m_renderer{};
		SDL_Window* m_window{};
		Color m_clearColor{};
		glm::ivec2 m_resolution{};
		glm::vec2 m_cameraPosition{};

		SDL_Texture* m_screen{}; // Without a window, everything ends up here
		SDL_Texture* m_view{}; // The world, before it is zoomed
		bool m_isDrawingView{};
		SDL_Texture* m_lightMap{};
		SDL_Texture* m_shadowedLight{}; // One light, before it is added to the others
		SDL_Texture* m_lightTexture{}; // A round light that fades out towards its edge

	public:
		// Without a window, everything is drawn on a texture for someone else to show. That needs a graphics card.
		void Init(SDL_Window* window, const glm::ivec2& resolution);

		// Every frame starts with an empty screen, and shows up once everything is drawn
		void Clear() const;
		void Present() const;

		void Destroy();

		// Everything is drawn relative to this position
		void SetCameraPosition(const glm::vec2& position) { m_cameraPosition = position; }
		const glm::vec2& GetCameraPosition() const { return m_cameraPosition; }

		// The part of the world that is on the screen now
		FloatRect GetVisibleArea() const;

		void RenderTexture(const Texture2D& texture, const glm::vec2& position, const TextureStyle& style = {}) const;
		// Draws only this part of the texture
		void RenderTexture(const Texture2D& texture, const glm::vec2& position, const Rect& source, const TextureStyle& style = {}) const;

		// Blends the color over what is already there, so its alpha matters
		void RenderRect(const Rect& rect, const Color& color) const;
		void RenderLine(const glm::ivec2& start, const glm::ivec2& end, const Color& color) const;

		// A soft round light, added to what is already there. Its alpha is how strong it is.
		void RenderLight(const glm::vec2& center, const glm::vec2& size, const Color& color) const;
		// The same with parts where this light doesn't come, or only a little. The light of others still does.
		void RenderLight(const glm::vec2& center, const glm::vec2& size, const Color& color, const std::vector<Quad>& shadows, float shadowStrength) const;

		// What is drawn between these two only decides how light everything before it is. It starts out black, the ambient light
		// is added everywhere at the end, and white is as light as it was drawn.
		void BeginLighting() const;
		void EndLighting(const Color& ambient) const;

		// What is drawn between these two becomes a picture first. Then it is shown this many times larger, with this
		// position on it in the middle of the screen. Light can be a part of it.
		void BeginView();
		void EndView(const glm::vec2& center, float zoom);

		// Only for the parts of the engine that create textures
		SDL_Renderer* GetSDLRenderer() const { return m_renderer; }

		const glm::ivec2& GetResolution() const { return m_resolution; }
		void SetFullscreen(bool isFullscreen) const;

		// What was drawn in the last frame, or nullptr when that is in the window
		SDL_Texture* GetScreen() const { return m_screen; }
		// Changes how much of the world fits on that texture, and how many whole times larger than that it is. The scale matters
		// while the camera zooms, just like the size of a window. Does nothing for a game in a window.
		void SetScreen(const glm::ivec2& resolution, int scale);

		const Color& GetBackgroundColor() const { return m_clearColor; }
		void SetBackgroundColor(const Color& color) { m_clearColor = color; }

	private:
		void CreateScreen(int scale);
		void CreateViewTextures();
		void CreateLightTexture();
		SDL_Texture* CreateScreenTexture(std::uint32_t blendMode) const;
		void RenderScreenTexture(SDL_Texture* pTexture) const;
		glm::ivec2 ToScreen(const glm::vec2& position) const;
	};
}

