#pragma once
#include <array>
#include <memory>
#include <string>
#include <vector>
#include <glm/vec2.hpp>

#include "Tyche/Core/Rect.h"
#include "Tyche/Rendering/Color.h"

namespace tyche
{
	class Texture2D;

	/**
	 * A font made of pixels. The image holds the 96 ASCII characters from space onwards in white,
	 * in 6 rows of 16 cells. Each character is as wide as its pixels.
	 */
	class BitmapFont final
	{
	public:
		explicit BitmapFont(const std::string& fullPath);
		~BitmapFont() = default;

		BitmapFont(const BitmapFont&) = delete;
		BitmapFont(BitmapFont&&) = delete;
		BitmapFont& operator=(const BitmapFont&) = delete;
		BitmapFont& operator=(BitmapFont&&) = delete;

		void Render(const std::string& text, const glm::vec2& position, const Color& color, int scale = 1) const;
		// The position is the middle of the top of the text
		void RenderCentered(const std::string& text, const glm::vec2& position, const Color& color, int scale = 1) const;

		int GetWidth(const std::string& text) const;
		int GetHeight() const { return m_Glyphs[0].h; }

		// Splits the text into lines that fit in the width
		std::vector<std::string> Wrap(const std::string& text, int maxWidth) const;

	private:
		const Rect& GetGlyph(char character) const;

		std::unique_ptr<Texture2D> m_pTexture{};
		std::array<Rect, 96> m_Glyphs{};
	};
}
