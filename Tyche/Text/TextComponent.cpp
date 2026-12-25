#include "Tyche/Text/TextComponent.h"
#include <stdexcept>
#include <SDL3_ttf/SDL_ttf.h>
#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Rendering/Texture2D.h"
#include "Tyche/Rendering/TextureComponent.h"
#include "Tyche/Scene/GameObject.h"
#include "Tyche/Text/Font.h"

void tyche::TextComponent::SetFont(std::shared_ptr<Font> pFont)
{
	m_pFont = pFont;
	m_HasChanged = true;
}

void tyche::TextComponent::SetText(const std::string& text)
{
	m_Text = text;
	m_HasChanged = true;
}

void tyche::TextComponent::SetColor(unsigned char r, unsigned char g, unsigned char b)
{
	m_Color = { r, g, b, 255 };
	m_HasChanged = true;
}

void tyche::TextComponent::Update()
{
	if (!m_HasChanged) return;

	ReloadTexture();

	m_HasChanged = false;
}

void tyche::TextComponent::ReloadTexture()
{
	if (!m_pFont) return;

	if (m_pTextureRenderer == nullptr)
	{
		m_pTextureRenderer = GetOwner()->GetComponent<TextureComponent>();

		if (m_pTextureRenderer == nullptr) return;
	}

	if (m_Text.empty())
	{
		m_pTextureRenderer->SetTexture(std::make_shared<Texture2D>(nullptr));
		return;
	}

	// Create a texture using the current font, text and color
	const auto surf = TTF_RenderText_Blended(m_pFont->GetFont(), m_Text.c_str(), m_Text.size(), { m_Color.r, m_Color.g, m_Color.b, m_Color.a });
	if (surf == nullptr)
	{
		throw std::runtime_error(std::string("Render text failed: ") + SDL_GetError());
	}
	const auto texture = SDL_CreateTextureFromSurface(Renderer::GetInstance().GetSDLRenderer(), surf);
	if (texture == nullptr)
	{
		throw std::runtime_error(std::string("Create text texture from surface failed: ") + SDL_GetError());
	}
	SDL_DestroySurface(surf);

	// Set the new texture to the texture renderer
	m_pTextureRenderer->SetTexture(std::make_shared<Texture2D>(texture));
}