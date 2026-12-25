#pragma once
#include <memory>
#include <string>
#include <vector>
#include <glm/vec2.hpp>

#include "Arche/Rendering/Color.h"
#include "Arche/Scene/Component.h"

namespace arche
{
	class Texture2D;

	/**
	 * A level made of small tiles that all come from one picture. The tiles in that picture are numbered from 0,
	 * from left to right and then from top to bottom.
	 *
	 * Which tile goes where is in a .csv file, with a line for every row and -1 where nothing is. The free editor Tiled
	 * exports its maps like that.
	 */
	class TileMapComponent final : public Component
	{
	public:
		static constexpr int Empty{ -1 };

		void FixedUpdate() override;
		void Render() const override;
		void RenderOwnLight() const override;
		std::optional<FloatRect> GetWorldArea() const override;
		void DescribeProperties(PropertyList& properties) override;

		void SetTexture(const std::string& file);
		void SetTileSize(const glm::ivec2& size);
		void LoadTiles(const std::string& file);

		// Nobody can walk through a solid tile, and a platform only stops whoever falls on top of it.
		// They work from the next fixed update, and they also block the light of lamps with shadows.
		void SetSolidTiles(const std::vector<int>& tiles);
		void SetPlatformTiles(const std::vector<int>& tiles);

		// The number of columns and rows
		glm::ivec2 GetSize() const { return m_Size; }
		// Empty outside of the map
		int GetTile(const glm::ivec2& cell) const;
		// The cell at this position in the world, which can be outside of the map
		glm::ivec2 GetCell(const glm::vec2& position) const;

	private:
		void Render(const Color& tint) const;
		void CreateColliders();
		void AddCollider(const glm::ivec2& cell, const glm::ivec2& size, bool isPlatform);

		std::shared_ptr<Texture2D> m_pTexture{};
		glm::ivec2 m_TileSize{ 16, 16 };

		std::string m_File{};
		std::vector<int> m_Tiles{};
		glm::ivec2 m_Size{};

		std::vector<int> m_SolidTiles{};
		std::vector<int> m_PlatformTiles{};
		std::vector<GameObject*> m_pColliders{};
		bool m_HasChanged{};
	};
}
