#pragma once
#include "Tyche/Sound/SoundSystem.h"

namespace tyche
{
	class NullSoundSystem final : public SoundSystem
	{
	public:
		NullSoundSystem() = default;

		void PlaySound(SoundGroup, const std::string&, int, const SoundDetails&) override {}
		void PlayLoop(SoundGroup, const std::string&, int, float) override {}
		void StopLoop(SoundGroup, float) override {}
		void SetMuffle(SoundGroup, float) override {}
		void SetVolume(SoundGroup, int) override {}
	};
}
