#include <stdexcept>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include "Arche/Core/ResourceManager.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/Texture2D.h"
#include "Arche/Text/BitmapFont.h"
#include "Arche/Text/Font.h"

using namespace arche;

void ResourceManager::Init(const std::string& dataPath)
{
	m_dataPath = dataPath;

	if (TTF_Init() != 0)
	{
		throw std::runtime_error(std::string("Failed to load support for fonts: ") + SDL_GetError());
	}
}

void ResourceManager::Destroy()
{
	m_Textures.clear();
	m_Fonts.clear();
	m_BitmapFonts.clear();
	TTF_Quit();
}

void ResourceManager::ReleaseUnused()
{
	const auto isUnused = [](const auto& pair) { return pair.second.use_count() <= 1; };

	std::erase_if(m_Textures, isUnused);
	std::erase_if(m_Fonts, isUnused);
	std::erase_if(m_BitmapFonts, isUnused);
}

std::shared_ptr<Texture2D> ResourceManager::LoadTexture(const std::string& file)
{
	if (m_Textures.contains(file))
	{
		return m_Textures[file];
	}
	
	const auto fullPath = m_dataPath + file;
	auto texture = IMG_LoadTexture(Renderer::GetInstance().GetSDLRenderer(), fullPath.c_str());
	if (texture == nullptr)
	{
		throw std::runtime_error(std::string("Failed to load texture: ") + SDL_GetError());
	}
	m_Textures[file] = std::make_shared<Texture2D>(texture, file);

	return m_Textures[file];
}

std::shared_ptr<Font> ResourceManager::LoadFont(const std::string& file, unsigned int size)
{
	// The same file at another size is another font
	auto& pFont{ m_Fonts[{ file, size }] };
	if (!pFont)
		pFont = std::make_shared<Font>(m_dataPath + file, size);

	return pFont;
}

std::shared_ptr<BitmapFont> ResourceManager::LoadBitmapFont(const std::string& file)
{
	auto& pFont{ m_BitmapFonts[file] };
	if (!pFont)
		pFont = std::make_shared<BitmapFont>(m_dataPath + file);

	return pFont;
}
