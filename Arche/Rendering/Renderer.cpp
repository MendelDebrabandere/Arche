#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>
#include <SDL3/SDL.h>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/Texture2D.h"

namespace
{
	SDL_FRect ToSDL(const arche::Rect& rect)
	{
		SDL_FRect result{};
		const SDL_Rect pixels{ rect.x, rect.y, rect.w, rect.h };
		SDL_RectToFRect(&pixels, &result);
		return result;
	}

	// Only scale by whole numbers, so that every pixel of the game stays equally large
	void SetLogicalSize(SDL_Renderer* pRenderer, const glm::ivec2& resolution)
	{
		SDL_SetRenderLogicalPresentation(pRenderer, resolution.x, resolution.y, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
	}

	SDL_Texture* CreateTarget(SDL_Renderer* pRenderer, const glm::ivec2& size)
	{
		SDL_Texture* pTexture{ SDL_CreateTexture(pRenderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, size.x, size.y) };
		if (!pTexture)
			throw std::runtime_error(std::string("Failed to create a texture to draw on: ") + SDL_GetError());
		return pTexture;
	}
}

void arche::Renderer::Init(SDL_Window* window, const glm::ivec2& resolution)
{
	m_window = window;
	m_resolution = resolution;
	m_renderer = window ? SDL_CreateRenderer(window, nullptr) : SDL_CreateGPURenderer(nullptr, nullptr); // SDL knows what works best on this computer
	if (m_renderer == nullptr)
	{
		throw std::runtime_error(std::string("Failed to start drawing: ") + SDL_GetError());
	}

	SDL_SetDefaultTextureScaleMode(m_renderer, SDL_SCALEMODE_NEAREST);
	SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);
	if (window)
		SetLogicalSize(m_renderer, resolution);
	else
		CreateScreen(1);

	CreateViewTextures();
	CreateLightTexture();
}

// At the resolution of the game, so that everything has the same pixels
SDL_Texture* arche::Renderer::CreateScreenTexture(std::uint32_t blendMode) const
{
	SDL_Texture* pTexture{ CreateTarget(m_renderer, m_resolution) };
	SDL_SetTextureBlendMode(pTexture, blendMode);
	return pTexture;
}

void arche::Renderer::CreateScreen(int scale)
{
	SDL_DestroyTexture(m_screen);
	m_screen = CreateTarget(m_renderer, m_resolution * scale);
	SDL_SetRenderTarget(m_renderer, m_screen);
	SetLogicalSize(m_renderer, m_resolution);
}

void arche::Renderer::SetScreen(const glm::ivec2& resolution, int scale)
{
	if (!m_screen) return;

	const glm::ivec2 size{ m_screen->w, m_screen->h };
	const bool hasNewResolution{ resolution != m_resolution };
	m_resolution = resolution;
	if (hasNewResolution)
		CreateViewTextures();
	if (hasNewResolution || size != resolution * scale)
		CreateScreen(scale);
}

void arche::Renderer::CreateViewTextures()
{
	SDL_DestroyTexture(m_view);
	SDL_DestroyTexture(m_lightMap);
	SDL_DestroyTexture(m_shadowedLight);
	m_view = CreateScreenTexture(SDL_BLENDMODE_NONE);
	m_lightMap = CreateScreenTexture(SDL_BLENDMODE_MOD);
	m_shadowedLight = CreateScreenTexture(SDL_BLENDMODE_ADD);
}

void arche::Renderer::CreateLightTexture()
{
	constexpr int size{ 128 };
	std::vector<Color> pixels{};
	for (int y{}; y < size; ++y)
	{
		for (int x{}; x < size; ++x)
		{
			const glm::vec2 fromCenter{ (glm::vec2{ x, y } + 0.5f) / (size / 2.f) - 1.f };
			const float strength{ glm::max(0.f, 1.f - glm::dot(fromCenter, fromCenter)) };
			pixels.push_back({ 255, 255, 255, static_cast<std::uint8_t>(strength * strength * 255.f) });
		}
	}

	m_lightTexture = SDL_CreateTexture(m_renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, size, size);
	if (!m_lightTexture)
		throw std::runtime_error(std::string("Failed to create the texture for light: ") + SDL_GetError());

	SDL_UpdateTexture(m_lightTexture, nullptr, pixels.data(), size * static_cast<int>(sizeof(Color)));
	SDL_SetTextureBlendMode(m_lightTexture, SDL_BLENDMODE_ADD);
	SDL_SetTextureScaleMode(m_lightTexture, SDL_SCALEMODE_LINEAR);
}

void arche::Renderer::Clear() const
{
	SDL_SetRenderDrawColor(m_renderer, m_clearColor.r, m_clearColor.g, m_clearColor.b, m_clearColor.a);
	SDL_RenderClear(m_renderer);
}

void arche::Renderer::Present() const
{
	SDL_RenderPresent(m_renderer);
}

void arche::Renderer::Destroy()
{
	if (m_renderer != nullptr)
	{
		SDL_DestroyTexture(m_screen);
		SDL_DestroyTexture(m_view);
		SDL_DestroyTexture(m_lightMap);
		SDL_DestroyTexture(m_shadowedLight);
		SDL_DestroyTexture(m_lightTexture);
		SDL_DestroyRenderer(m_renderer);
		m_renderer = nullptr;
	}
}

arche::FloatRect arche::Renderer::GetVisibleArea() const
{
	return { m_cameraPosition.x, m_cameraPosition.y, static_cast<float>(m_resolution.x), static_cast<float>(m_resolution.y) };
}

void arche::Renderer::RenderTexture(const Texture2D& texture, const glm::vec2& position, const TextureStyle& style) const
{
	const glm::ivec2 size{ texture.GetSize() };
	RenderTexture(texture, position, Rect{ 0, 0, size.x, size.y }, style);
}

void arche::Renderer::RenderTexture(const Texture2D& texture, const glm::vec2& position, const Rect& source, const TextureStyle& style) const
{
	const glm::vec2 topLeft{ ToScreen(position) };
	const SDL_FRect sourcePixels{ ToSDL(source) };
	const float fullWidth{ sourcePixels.w * style.Scale };
	const float width{ fullWidth * style.Width };
	const SDL_FRect target{ topLeft.x + std::trunc((fullWidth - width) / 2.f), topLeft.y, std::trunc(width), std::trunc(sourcePixels.h * style.Scale) };

	// Other objects can share this texture, so set these every time
	SDL_SetTextureColorMod(texture.GetSDLTexture(), style.Tint.r, style.Tint.g, style.Tint.b);
	SDL_SetTextureAlphaMod(texture.GetSDLTexture(), style.Tint.a);
	SDL_RenderTextureRotated(m_renderer, texture.GetSDLTexture(), &sourcePixels, &target, 0, nullptr, style.IsFlipped ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void arche::Renderer::RenderRect(const Rect& rect, const Color& color) const
{
	const glm::ivec2 topLeft{ ToScreen({ rect.x, rect.y }) };
	const SDL_FRect target{ ToSDL({ topLeft.x, topLeft.y, rect.w, rect.h }) };

	SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
	SDL_RenderFillRect(m_renderer, &target);
}

void arche::Renderer::RenderLine(const glm::ivec2& start, const glm::ivec2& end, const Color& color) const
{
	const glm::vec2 from{ ToScreen(start) };
	const glm::vec2 to{ ToScreen(end) };

	SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
	SDL_RenderLine(m_renderer, from.x, from.y, to.x, to.y);
}

void arche::Renderer::RenderLight(const glm::vec2& center, const glm::vec2& size, const Color& color) const
{
	const glm::vec2 topLeft{ ToScreen(center - size / 2.f) };
	const SDL_FRect target{ topLeft.x, topLeft.y, std::trunc(size.x), std::trunc(size.y) };

	SDL_SetTextureColorMod(m_lightTexture, color.r, color.g, color.b);
	SDL_SetTextureAlphaMod(m_lightTexture, color.a);
	SDL_RenderTexture(m_renderer, m_lightTexture, nullptr, &target);
}

void arche::Renderer::RenderLight(const glm::vec2& center, const glm::vec2& size, const Color& color, const std::vector<Quad>& shadows, float shadowStrength) const
{
	if (shadows.empty())
	{
		RenderLight(center, size, color);
		return;
	}

	SDL_Texture* pTarget{ SDL_GetRenderTarget(m_renderer) };
	SDL_SetRenderTarget(m_renderer, m_shadowedLight);
	SDL_SetRenderDrawColor(m_renderer, 0, 0, 0, 255);
	SDL_RenderClear(m_renderer);
	RenderLight(center, size, color);

	const SDL_FColor shadowColor{ 0.f, 0.f, 0.f, shadowStrength };
	std::vector<SDL_Vertex> vertices{};
	for (const Quad& quad : shadows)
	{
		for (const int corner : { 0, 1, 2, 0, 2, 3 })
		{
			const glm::vec2 position{ quad[corner] - glm::floor(m_cameraPosition) };
			vertices.push_back({ { position.x, position.y }, shadowColor, {} });
		}
	}
	SDL_RenderGeometry(m_renderer, nullptr, vertices.data(), static_cast<int>(vertices.size()), nullptr, 0);

	SDL_SetRenderTarget(m_renderer, pTarget);
	RenderScreenTexture(m_shadowedLight);
}

void arche::Renderer::BeginLighting() const
{
	SDL_SetRenderTarget(m_renderer, m_lightMap);
	SDL_SetRenderDrawColor(m_renderer, 0, 0, 0, 255);
	SDL_RenderClear(m_renderer);
}

void arche::Renderer::EndLighting(const Color& ambient) const
{
	SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_ADD);
	SDL_SetRenderDrawColor(m_renderer, ambient.r, ambient.g, ambient.b, 255);
	SDL_RenderFillRect(m_renderer, nullptr);
	SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);

	SDL_SetRenderTarget(m_renderer, m_isDrawingView ? m_view : m_screen);
	RenderScreenTexture(m_lightMap);
}

void arche::Renderer::RenderScreenTexture(SDL_Texture* pTexture) const
{
	const SDL_FRect screen{ ToSDL({ 0, 0, m_resolution.x, m_resolution.y }) };
	SDL_RenderTexture(m_renderer, pTexture, nullptr, &screen);
}

void arche::Renderer::BeginView()
{
	m_isDrawingView = true;
	SDL_SetRenderTarget(m_renderer, m_view);
	Clear();
}

void arche::Renderer::EndView(const glm::vec2& center, float zoom)
{
	m_isDrawingView = false;
	SDL_SetRenderTarget(m_renderer, m_screen);

	const glm::vec2 size{ glm::vec2{ m_resolution } * zoom };
	const glm::vec2 topLeft{ glm::vec2{ m_resolution } / 2.f - center * zoom };
	const SDL_FRect target{ topLeft.x, topLeft.y, size.x, size.y };
	SDL_RenderTexture(m_renderer, m_view, nullptr, &target);
}

glm::ivec2 arche::Renderer::ToScreen(const glm::vec2& position) const
{
	// Round the camera separately, so that everything moves by the same whole pixels when it scrolls
	return glm::floor(position) - glm::floor(m_cameraPosition);
}

void arche::Renderer::SetFullscreen(bool isFullscreen) const
{
	SDL_SetWindowFullscreen(m_window, isFullscreen);
}
