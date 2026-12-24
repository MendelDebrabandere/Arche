#pragma once
#include <memory>

#include "Arche/Core/TaskThread.h"
#include "Arche/Sound/SoundSystem.h"

namespace arche
{
	// Does everything on its own thread, so that the game never waits for a file
	class SDLSoundSystem final : public SoundSystem
	{
	public:
		SDLSoundSystem();
		~SDLSoundSystem() override;
		SDLSoundSystem(const SDLSoundSystem&) = delete;
		SDLSoundSystem(SDLSoundSystem&&) = delete;
		SDLSoundSystem& operator=(const SDLSoundSystem&) = delete;
		SDLSoundSystem& operator=(SDLSoundSystem&&) = delete;

		void PlaySound(SoundGroup group, const std::string& fileName, int volume, const SoundDetails& details) override;
		void PlayLoop(SoundGroup group, const std::string& fileName, int volume, float fadeTime) override;
		void StopLoop(SoundGroup group, float fadeTime) override;
		void SetMuffle(SoundGroup group, float amount) override;
		void SetVolume(SoundGroup group, int volume) override;

	private:
		class Mixer;

		std::unique_ptr<Mixer> m_pMixer; // Only the thread uses it
		TaskThread m_Thread{}; // The last one, so that it stops before the mixer is gone
	};
}
