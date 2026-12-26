#pragma once
#include <memory>
#include <glm/vec2.hpp>

#include "Editor/Document.h"

namespace tyche
{
	class Texture2D;

	/**
	 * Shows a picture. The wheel zooms, and dragging looks around.
	 */
	class ImageDocument final : public Document
	{
	public:
		explicit ImageDocument(const std::string& file);

		void Show() override;

	private:
		void ShowBar();
		void ShowPicture();

		std::shared_ptr<Texture2D> m_pTexture{};
		float m_Zoom{ 1.f };
		glm::vec2 m_Middle{}; // Which spot of the picture is in the middle of the tab
		bool m_IsFitting{ true }; // Until someone looks around
	};
}
