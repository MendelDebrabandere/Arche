#include "Arche/Rendering/TileMapComponent.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <glm/common.hpp>

#include "Arche/Core/ResourceManager.h"
#include "Arche/Physics/ColliderComponent.h"
#include "Arche/Physics/PhysicsComponent.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/Texture2D.h"
#include "Arche/Scene/GameObject.h"
#include "Arche/Scene/PropertyList.h"

using namespace arche;

void TileMapComponent::FixedUpdate()
{
	if (m_HasChanged)
		CreateColliders();
}

void TileMapComponent::Render() const
{
	Render({ 255, 255, 255, 255 });
}

void TileMapComponent::RenderOwnLight() const
{
	Render({ 0, 0, 0, 255 });
}

void TileMapComponent::Render(const Color& tint) const
{
	if (!m_pTexture) return;

	const auto& renderer{ Renderer::GetInstance() };
	const glm::vec2 position{ m_pOwner->GetTransform()->GetWorldPosition() };
	const int columns{ static_cast<int>(m_pTexture->GetSize().x) / m_TileSize.x };

	// Only what is on the screen, so that a level can be as large as it wants
	const FloatRect area{ renderer.GetVisibleArea() };
	const glm::ivec2 first{ glm::max(GetCell({ area.x, area.y }), glm::ivec2{}) };
	const glm::ivec2 last{ glm::min(GetCell({ area.x + area.w, area.y + area.h }), m_Size - 1) };
	for (int y{ first.y }; y <= last.y; ++y)
	{
		for (int x{ first.x }; x <= last.x; ++x)
		{
			const int tile{ GetTile({ x, y }) };
			if (tile == Empty) continue;

			const Rect source{ tile % columns * m_TileSize.x, tile / columns * m_TileSize.y, m_TileSize.x, m_TileSize.y };
			renderer.RenderTexture(*m_pTexture, position + glm::vec2{ glm::ivec2{ x, y } * m_TileSize }, source, { .Tint = tint });
		}
	}
}

std::optional<FloatRect> TileMapComponent::GetWorldArea() const
{
	const glm::vec2 position{ m_pOwner->GetTransform()->GetWorldPosition() };
	const glm::vec2 size{ m_Size * m_TileSize };
	return FloatRect{ position.x, position.y, size.x, size.y };
}

void TileMapComponent::DescribeProperties(PropertyList& properties)
{
	const std::string texture{ m_pTexture ? m_pTexture->GetFile() : "" };
	properties.Add("texture", texture, [this](const std::string& file) { SetTexture(file); });
	properties.Add("tile_width", m_TileSize.x, [this](int width) { SetTileSize({ width, m_TileSize.y }); });
	properties.Add("tile_height", m_TileSize.y, [this](int height) { SetTileSize({ m_TileSize.x, height }); });
	properties.Add("tiles", m_File, [this](const std::string& file) { LoadTiles(file); });
	properties.Add("solid_tiles", m_SolidTiles, [this](const std::vector<int>& tiles) { SetSolidTiles(tiles); });
	properties.Add("platform_tiles", m_PlatformTiles, [this](const std::vector<int>& tiles) { SetPlatformTiles(tiles); });
}

void TileMapComponent::SetTexture(const std::string& file)
{
	m_pTexture = ResourceManager::GetInstance().LoadTexture(file);
}

void TileMapComponent::SetTileSize(const glm::ivec2& size)
{
	if (size.x < 1 || size.y < 1)
		throw std::runtime_error("a tile needs to be at least 1 pixel large");

	m_TileSize = size;
	m_HasChanged = true;
}

void TileMapComponent::LoadTiles(const std::string& file)
{
	std::ifstream stream{ ResourceManager::GetInstance().GetFullPath(file) };
	if (!stream)
		throw std::runtime_error("Failed to open the tiles " + file);

	std::vector<int> tiles{};
	glm::ivec2 size{};
	std::string line{};
	while (std::getline(stream, line))
	{
		const size_t rowStart{ tiles.size() };
		std::ranges::replace(line, ',', ' ');
		std::istringstream row{ line };
		for (int tile{}; row >> tile;)
			tiles.push_back(tile);

		const int width{ static_cast<int>(tiles.size() - rowStart) };
		if (!row.eof() || (size.y > 0 && width != size.x))
			throw std::runtime_error(file + " line " + std::to_string(size.y + 1) + " needs as many numbers as the other lines");

		size = { width, size.y + 1 };
	}

	m_File = file;
	m_Tiles = std::move(tiles);
	m_Size = size;
	m_HasChanged = true;
}

void TileMapComponent::SetSolidTiles(const std::vector<int>& tiles)
{
	m_SolidTiles = tiles;
	m_HasChanged = true;
}

void TileMapComponent::SetPlatformTiles(const std::vector<int>& tiles)
{
	m_PlatformTiles = tiles;
	m_HasChanged = true;
}

int TileMapComponent::GetTile(const glm::ivec2& cell) const
{
	if (cell.x < 0 || cell.y < 0 || cell.x >= m_Size.x || cell.y >= m_Size.y) return Empty;
	return m_Tiles[static_cast<size_t>(cell.y * m_Size.x + cell.x)];
}

glm::ivec2 TileMapComponent::GetCell(const glm::vec2& position) const
{
	return glm::floor((position - m_pOwner->GetTransform()->GetWorldPosition()) / glm::vec2{ m_TileSize });
}

// Tiles next to each other share one collider. That is faster than one for each tile, and there are no edges to trip over.
void TileMapComponent::CreateColliders()
{
	m_HasChanged = false;
	for (GameObject* pCollider : m_pColliders)
		pCollider->Destroy();
	m_pColliders.clear();

	std::vector<bool> isDone(m_Tiles.size());
	const auto fits = [&](const std::vector<int>& tiles, const glm::ivec2& cell)
		{
			const int tile{ GetTile(cell) };
			return tile != Empty && !isDone[static_cast<size_t>(cell.y * m_Size.x + cell.x)] && std::ranges::find(tiles, tile) != tiles.end();
		};

	for (int y{}; y < m_Size.y; ++y)
	{
		for (int x{}; x < m_Size.x; ++x)
		{
			const bool isPlatform{ fits(m_PlatformTiles, { x, y }) };
			const std::vector<int>& tiles{ isPlatform ? m_PlatformTiles : m_SolidTiles };
			if (!fits(tiles, { x, y })) continue;

			// As far to the right as possible, and then down as long as the whole row fits
			glm::ivec2 size{ 1, 1 };
			while (fits(tiles, { x + size.x, y }))
				++size.x;

			const auto rowFits = [&](int row)
				{
					for (int column{ x }; column < x + size.x; ++column)
					{
						if (!fits(tiles, { column, row })) return false;
					}
					return true;
				};
			// Every row of platforms can be stood on, so those stay apart
			while (!isPlatform && rowFits(y + size.y))
				++size.y;

			for (int row{ y }; row < y + size.y; ++row)
				std::fill_n(isDone.begin() + row * m_Size.x + x, size.x, true);
			AddCollider({ x, y }, size, isPlatform);
		}
	}
}

void TileMapComponent::AddCollider(const glm::ivec2& cell, const glm::ivec2& size, bool isPlatform)
{
	GameObject* pCollider{ m_pOwner->CreateGameObject() };
	pCollider->SetSaved(false);
	pCollider->GetTransform()->SetLocalPosition(glm::vec2{ cell * m_TileSize });
	const auto pBox{ pCollider->AddComponent<ColliderComponent>() };
	pBox->SetSize(glm::vec2{ size * m_TileSize });
	pBox->SetBlockingLight(true);

	const auto pPhysics{ pCollider->AddComponent<PhysicsComponent>() };
	pPhysics->SetPhysicsSettings(false, true, true);
	pPhysics->SetPlatform(isPlatform);
	m_pColliders.push_back(pCollider);
}
