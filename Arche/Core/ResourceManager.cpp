#include <stdexcept>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "Arche/Core/ResourceManager.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/Texture2D.h"
#include "Arche/Text/BitmapFont.h"
#include "Arche/Text/Font.h"

using namespace arche;

void ResourceManager::Init(const std::string& dataPath)
{
	m_dataPath = dataPath;

	if (!TTF_Init())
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

	m_Textures[file] = std::make_shared<Texture2D>(ReadTexture(file), file);

	return m_Textures[file];
}

void ResourceManager::Reload(const std::string& file)
{
	const auto it{ m_Textures.find(file) };
	if (it != m_Textures.end())
		it->second->Replace(ReadTexture(file));
}

SDL_Texture* ResourceManager::ReadTexture(const std::string& file) const
{
	const std::string fullPath{ m_dataPath + file };
	SDL_Texture* pTexture{ IMG_LoadTexture(Renderer::GetInstance().GetSDLRenderer(), fullPath.c_str()) };
	if (!pTexture)
		throw std::runtime_error(std::string("Failed to load texture: ") + SDL_GetError());

	return pTexture;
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
