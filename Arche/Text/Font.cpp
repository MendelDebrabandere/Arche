#include <stdexcept>
#include <SDL3_ttf/SDL_ttf.h>
#include "Arche/Text/Font.h"

TTF_Font* arche::Font::GetFont() const {
	return m_font;
}

arche::Font::Font(const std::string& fullPath, unsigned int size)
	: m_font(nullptr)
{
	m_font = TTF_OpenFont(fullPath.c_str(), static_cast<float>(size));
	if (m_font == nullptr) 
	{
		throw std::runtime_error(std::string("Failed to load font: ") + SDL_GetError());
	}
}

arche::Font::~Font()
{
	TTF_CloseFont(m_font);
}
