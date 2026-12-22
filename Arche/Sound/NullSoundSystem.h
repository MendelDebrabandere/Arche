#pragma once
#include "Arche/Sound/SoundSystem.h"

namespace arche
{
	class NullSoundSystem final : public SoundSystem
	{
	public:
		NullSoundSystem() = default;

		void PlaySound(const std::string&, int, int) override {}
		void PlayMusic(const std::string&, int, int) override {}
		void ToggleMusic(bool /*val*/) override {}

	};
}
