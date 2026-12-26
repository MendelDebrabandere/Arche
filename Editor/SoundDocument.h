#pragma once
#include "Tyche/Sound/SDLSoundSystem.h"
#include "Editor/Document.h"

namespace tyche
{
	/**
	 * Lets someone hear a sound. It has its own sound system, so it also works without a game.
	 */
	class SoundDocument final : public Document
	{
	public:
		using Document::Document;

		void Show() override;

	private:
		SDLSoundSystem m_Sound{};
		bool m_IsPlaying{};
	};
}
