#pragma once

namespace tyche
{
	// Which frames of a sprite sheet to play. The frames are numbered from left to right, and then from top to bottom.
	struct SpriteAnimation
	{
		int Rows{ 1 };
		int Columns{ 1 };
		int FirstFrame{};
		int FrameCount{}; // 0 plays the whole sheet
		int StartFrame{}; // Where in the animation it begins. After the last frame it goes on from the first one.
		float FrameTime{ 0.13f };
	};
}
