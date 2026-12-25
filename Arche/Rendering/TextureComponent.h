#pragma once
#include <memory>
#include <glm/vec2.hpp>

#include "Arche/Scene/Component.h"

namespace arche
{
	class Texture2D;

	class TextureComponent final : public Component
	{
	public:
		void SetTexture(const std::shared_ptr<Texture2D>& pTexture);

		void Render() const override;
		void RenderOwnLight() const override;
		std::optional<FloatRect> GetWorldArea() const override;
		void DescribeProperties(PropertyList& properties) override;

		glm::vec2 GetTextureSize() const;

	private:
		std::shared_ptr<Texture2D> m_pTexture{};

	};
}
