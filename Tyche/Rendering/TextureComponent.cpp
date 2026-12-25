#include "Tyche/Rendering/TextureComponent.h"

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Rendering/Texture2D.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Scene/PropertyList.h"
#include "Tyche/Scene/Transform.h"

using namespace tyche;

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
