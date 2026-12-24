#include <SDL3/SDL.h>
#include "Arche/Rendering/Texture2D.h"

arche::Texture2D::~Texture2D()
{
	SDL_DestroyTexture(m_texture);
}

void arche::Texture2D::Replace(SDL_Texture* texture)
{
	SDL_DestroyTexture(m_texture);
	m_texture = texture;
}

glm::vec2 arche::Texture2D::GetSize() const
{
	glm::vec2 size{};
	SDL_GetTextureSize(m_texture, &size.x, &size.y);
	return size;
}

SDL_Texture* arche::Texture2D::GetSDLTexture() const
{
	return m_texture;
}

arche::Texture2D::Texture2D(SDL_Texture* texture, const std::string& file)
	: m_File{ file }
{
	m_texture = texture;
}
