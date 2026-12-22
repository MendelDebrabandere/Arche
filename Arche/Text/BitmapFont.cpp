#include "Arche/Text/BitmapFont.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <SDL_image.h>

#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/Texture2D.h"

using namespace arche;

namespace
{
	constexpr int g_Columns{ 16 };
	constexpr int g_Rows{ 6 };
	constexpr int g_LetterSpacing{ 1 };

	bool IsColumnEmpty(const SDL_Surface* pSurface, int x, int top, int height)
	{
		for (int y{ top }; y < top + height; ++y)
		{
			const auto pRow{ static_cast<const Uint8*>(pSurface->pixels) + y * pSurface->pitch };
			const Uint32 pixel{ reinterpret_cast<const Uint32*>(pRow)[x] };
			if ((pixel & pSurface->format->Amask) != 0)
				return false;
		}
		return true;
	}
}

BitmapFont::BitmapFont(const std::string& fullPath)
{
	SDL_Surface* pImage{ IMG_Load(fullPath.c_str()) };
	if (pImage == nullptr)
		throw std::runtime_error(std::string("Failed to load bitmap font: ") + SDL_GetError());

	SDL_Surface* pSurface{ SDL_ConvertSurfaceFormat(pImage, SDL_PIXELFORMAT_RGBA32, 0) };
	SDL_FreeSurface(pImage);

	const int cellWidth{ pSurface->w / g_Columns };
	const int cellHeight{ pSurface->h / g_Rows };

	for (int i{}; i < static_cast<int>(m_Glyphs.size()); ++i)
	{
		SDL_Rect& glyph{ m_Glyphs[i] };
		glyph = { i % g_Columns * cellWidth, i / g_Columns * cellHeight, cellWidth, cellHeight };

		while (glyph.w > 0 && IsColumnEmpty(pSurface, glyph.x + glyph.w - 1, glyph.y, glyph.h))
			--glyph.w;
	}
	m_Glyphs[0].w = cellWidth / 2; // A space has no pixels to measure

	m_pTexture = std::make_unique<Texture2D>(SDL_CreateTextureFromSurface(Renderer::GetInstance().GetSDLRenderer(), pSurface));
	SDL_FreeSurface(pSurface);
}

void BitmapFont::Render(const std::string& text, const glm::vec2& position, const SDL_Color& color, int scale) const
{
	float x{ position.x };
	for (const char character : text)
	{
		const SDL_Rect& glyph{ GetGlyph(character) };
		Renderer::GetInstance().RenderTexture(*m_pTexture, { x, position.y }, glyph, { .Tint = color, .Scale = static_cast<float>(scale) });
		x += static_cast<float>((glyph.w + g_LetterSpacing) * scale);
	}
}

void BitmapFont::RenderCentered(const std::string& text, const glm::vec2& position, const SDL_Color& color, int scale) const
{
	const int halfWidth{ GetWidth(text) * scale / 2 };
	Render(text, { position.x - static_cast<float>(halfWidth), position.y }, color, scale);
}

int BitmapFont::GetWidth(const std::string& text) const
{
	int width{};
	for (const char character : text)
	{
		width += GetGlyph(character).w + g_LetterSpacing;
	}
	return width;
}

std::vector<std::string> BitmapFont::Wrap(const std::string& text, int maxWidth) const
{
	std::vector<std::string> lines{};
	std::istringstream words{ text };
	std::string word{};
	while (words >> word)
	{
		if (!lines.empty() && GetWidth(lines.back() + ' ' + word) <= maxWidth)
			lines.back() += ' ' + word;
		else
			lines.push_back(word);
	}
	return lines;
}

const SDL_Rect& BitmapFont::GetGlyph(char character) const
{
	const int index{ character - ' ' };
	const bool isKnown{ index >= 0 && index < static_cast<int>(m_Glyphs.size()) };
	return m_Glyphs[isKnown ? index : '?' - ' '];
}
