#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace arche
{
	class Texture2D;

	/**
	 * A black cover for the screen that closes in the shape of a picture: its dark parts close first, and the light parts last.
	 * The picture is just as large as the resolution of the game.
	 */
	class WipePattern final
	{
	public:
		explicit WipePattern(const std::string& fullPath);
		~WipePattern();

		WipePattern(const WipePattern&) = delete;
		WipePattern(WipePattern&&) = delete;
		WipePattern& operator=(const WipePattern&) = delete;
		WipePattern& operator=(WipePattern&&) = delete;

		// 0 is open, and 1 covers everything
		void Render(float closed);

	private:
		std::vector<std::uint8_t> m_Brightness{}; // Of every pixel
		std::unique_ptr<Texture2D> m_pCover{};
		int m_Width{};
	};
}
