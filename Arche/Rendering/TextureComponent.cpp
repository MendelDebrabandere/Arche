#include "Arche/Rendering/TextureComponent.h"

#include "Arche/Core/ResourceManager.h"
#include "Arche/Rendering/Renderer.h"
#include "Arche/Rendering/Texture2D.h"
#include "Arche/Scene/GameObject.h"
#include "Arche/Scene/PropertyList.h"
#include "Arche/Scene/Transform.h"

using namespace arche;

void TextureComponent::SetTexture(const std::shared_ptr<Texture2D>& pTexture)
{
	m_pTexture = pTexture;
}

void TextureComponent::Render() const
{
	// If no texture has been assigned to this TextureComponent, do nothing
	if (!m_pTexture) return;

	// Render the current texture at the position defined by the transform
	Renderer::GetInstance().RenderTexture(*m_pTexture, m_pOwner->GetTransform()->GetWorldPosition());
}

void TextureComponent::RenderOwnLight() const
{
	if (m_pTexture)
		Renderer::GetInstance().RenderTexture(*m_pTexture, m_pOwner->GetTransform()->GetWorldPosition(), { .Tint = { 0, 0, 0, 255 } });
}

glm::vec2 TextureComponent::GetTextureSize() const
{
	return m_pTexture->GetSize();
}

std::optional<FloatRect> TextureComponent::GetWorldArea() const
{
	if (!m_pTexture) return std::nullopt;

	const glm::vec2 position{ m_pOwner->GetTransform()->GetWorldPosition() };
	const glm::vec2 size{ GetTextureSize() };
	return FloatRect{ position.x, position.y, size.x, size.y };
}

void TextureComponent::DescribeProperties(PropertyList& properties)
{
	const std::string file{ m_pTexture ? m_pTexture->GetFile() : "" };
	properties.Add("texture", file, [this](const std::string& newFile) { SetTexture(ResourceManager::GetInstance().LoadTexture(newFile)); });
}
