#pragma once
#include <memory>
#include <string>
#include "Tyche/Rendering/Color.h"
#include "Tyche/Rendering/TextureComponent.h"
#include "Tyche/Scene/Component.h"
#include "Tyche/Text/Font.h"

namespace tyche
{
	class TextComponent final : public Component
	{
	public:
		void SetFont(std::shared_ptr<Font> pFont);
		void SetText(const std::string& text);
		void SetColor(unsigned char r, unsigned char g, unsigned char b);

		void Update() override;

	private:
		void ReloadTexture();

		std::string m_Text{ " " };
		std::shared_ptr<Font> m_pFont{};
		Color m_Color{ 255,255,255,255 };

		bool m_HasChanged{};

		TextureComponent* m_pTextureRenderer{};
	};

}
