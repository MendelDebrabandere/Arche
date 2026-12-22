#pragma once
#include <string>
#include <map>
#include <memory>
#include <unordered_map>

#include "Arche/Core/Singleton.h"

namespace arche
{
	class Texture2D;
	class Font;
	class BitmapFont;
	class ResourceManager final : public Singleton<ResourceManager>
	{
	public:
		void Init(const std::string& data);
		void Destroy();

		// Lets go of everything that nobody holds on to anymore
		void ReleaseUnused();

		std::string GetFullPath(const std::string& file) const { return m_dataPath + file; }

		std::shared_ptr<Texture2D> LoadTexture(const std::string& file);
		std::shared_ptr<Font> LoadFont(const std::string& file, unsigned int size);
		std::shared_ptr<BitmapFont> LoadBitmapFont(const std::string& file);
	private:
		friend class Singleton<ResourceManager>;
		ResourceManager() = default;
		std::string m_dataPath;

		std::unordered_map<std::string, std::shared_ptr<Texture2D>> m_Textures{};
		std::map<std::pair<std::string, unsigned int>, std::shared_ptr<Font>> m_Fonts{};
		std::unordered_map<std::string, std::shared_ptr<BitmapFont>> m_BitmapFonts{};
	};
}
