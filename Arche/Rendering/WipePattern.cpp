#include "Arche/Rendering/WipePattern.h"

#include <stdexcept>
#include <SDL3_image/SDL_image.h>

#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/Texture2D.h"

using namespace arche;

WipePattern::WipePattern(const std::string& fullPath)
{
	SDL_Surface* pImage{ IMG_Load(fullPath.c_str()) };
	if (!pImage)
		throw std::runtime_error(std::string("Failed to load the wipe: ") + SDL_GetError());

	SDL_Surface* pSurface{ SDL_ConvertSurface(pImage, SDL_PIXELFORMAT_RGBA32) };
	SDL_DestroySurface(pImage);

	// It is grey, so the red is just as bright as the rest
	m_Width = pSurface->w;
	for (int y{}; y < pSurface->h; ++y)
	{
		const auto pRow{ reinterpret_cast<const Color*>(static_cast<const std::uint8_t*>(pSurface->pixels) + y * pSurface->pitch) };
		for (int x{}; x < m_Width; ++x)
			m_Brightness.push_back(pRow[x].r);
	}

	SDL_Texture* pCover{ SDL_CreateTexture(Renderer::GetInstance().GetSDLRenderer(), SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, m_Width, pSurface->h) };
	SDL_DestroySurface(pSurface);
	SDL_SetTextureBlendMode(pCover, SDL_BLENDMODE_BLEND);
	m_pCover = std::make_unique<Texture2D>(pCover);
}

WipePattern::~WipePattern() = default;

void WipePattern::Render(float closed)
{
	const int closedBrightness{ static_cast<int>(closed * 256.f) };
	std::vector<Color> pixels(m_Brightness.size());
	for (size_t i{}; i < pixels.size(); ++i)
	{
		pixels[i].a = m_Brightness[i] < closedBrightness ? 255 : 0;
	}

	SDL_UpdateTexture(m_pCover->GetSDLTexture(), nullptr, pixels.data(), m_Width * static_cast<int>(sizeof(Color)));
	Renderer::GetInstance().RenderTexture(*m_pCover, {});
}
