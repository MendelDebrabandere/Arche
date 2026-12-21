#include <cmath>
#include <stdexcept>
#include "Renderer.h"
#include "SceneManager.h"
#include "Texture2D.h"

int GetOpenGLDriverIndex()
{
	auto openglIndex = -1;
	const auto driverCount = SDL_GetNumRenderDrivers();
	for (auto i = 0; i < driverCount; i++)
	{
		SDL_RendererInfo info;
		if (!SDL_GetRenderDriverInfo(i, &info))
			if (!strcmp(info.name, "opengl"))
				openglIndex = i;
	}
	return openglIndex;
}

void arche::Renderer::Init(SDL_Window* window, const glm::ivec2& resolution)
{
	m_window = window;
	m_resolution = resolution;
	m_renderer = SDL_CreateRenderer(window, GetOpenGLDriverIndex(), SDL_RENDERER_ACCELERATED);
	if (m_renderer == nullptr) 
	{
		throw std::runtime_error(std::string("SDL_CreateRenderer Error: ") + SDL_GetError());
	}

	// Only scale by whole numbers, so that every pixel of the game stays equally large
	SDL_RenderSetLogicalSize(m_renderer, resolution.x, resolution.y);
	SDL_RenderSetIntegerScale(m_renderer, SDL_TRUE);
	SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);
}

void arche::Renderer::Render() const
{
	const auto& color = GetBackgroundColor();
	SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
	SDL_RenderClear(m_renderer);

	SceneManager::GetInstance().Render();

	SDL_RenderPresent(m_renderer);
}

void arche::Renderer::Destroy()
{
	if (m_renderer != nullptr)
	{
		SDL_DestroyRenderer(m_renderer);
		m_renderer = nullptr;
	}
}

void arche::Renderer::RenderTexture(const Texture2D& texture, const float x, const float y) const
{
	const SDL_Point position{ ToScreen(x, y) };
	SDL_Rect dst{ position.x, position.y, 0, 0 };
	SDL_QueryTexture(texture.GetSDLTexture(), nullptr, nullptr, &dst.w, &dst.h);
	SDL_RenderCopy(GetSDLRenderer(), texture.GetSDLTexture(), nullptr, &dst);
}

void arche::Renderer::RenderTexture(const Texture2D& texture, const float x, const float y, const float width, const float height, const SDL_Rect* clip, SDL_RendererFlip flip) const
{
	const SDL_Point position{ ToScreen(x, y) };
	const SDL_Rect dst{ position.x, position.y, static_cast<int>(width), static_cast<int>(height) };

	const SDL_Point rotationCenter{ dst.w / 2, dst.h / 2 };

	SDL_RenderCopyEx(GetSDLRenderer(), texture.GetSDLTexture(), clip, &dst, 0, &rotationCenter, flip);
}

void arche::Renderer::RenderRect(const SDL_Rect& rect, const SDL_Color& color) const
{
	const SDL_Point position{ ToScreen(static_cast<float>(rect.x), static_cast<float>(rect.y)) };
	const SDL_Rect dst{ position.x, position.y, rect.w, rect.h };

	SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
	SDL_RenderFillRect(m_renderer, &dst);
}

SDL_Point arche::Renderer::ToScreen(float x, float y) const
{
	// Round the camera separately, so that everything moves by the same whole pixels when it scrolls
	return { static_cast<int>(std::floor(x) - std::floor(m_cameraPosition.x)),
			static_cast<int>(std::floor(y) - std::floor(m_cameraPosition.y)) };
}

void arche::Renderer::ToggleFullscreen() const
{
	const bool isFullscreen{ (SDL_GetWindowFlags(m_window) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0 };
	SDL_SetWindowFullscreen(m_window, isFullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

inline SDL_Renderer* arche::Renderer::GetSDLRenderer() const { return m_renderer; }
