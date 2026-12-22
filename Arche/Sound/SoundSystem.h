#pragma once
#include <string>

namespace arche
{
	// What the player can set the volume of
	enum class SoundGroup
	{
		Music,
		Ambience,
		Effects,
		Voices
	};

	/**
	 * Plays files from the data folder. Every volume is a percentage.
	 * A group can play any number of sounds over each other, and one loop.
	 */
	class SoundSystem
	{
	public:
		SoundSystem() = default;
		virtual ~SoundSystem() = default;
		SoundSystem(const SoundSystem&) = delete;
		SoundSystem(SoundSystem&&) = delete;
		SoundSystem& operator=(const SoundSystem&) = delete;
		SoundSystem& operator=(SoundSystem&&) = delete;

		// Plays once
		virtual void PlaySound(SoundGroup group, const std::string& fileName, int volume) = 0;

		// Plays until another loop of this group replaces it, and fades from one to the other.
		// The same file just goes on, with the new volume.
		virtual void PlayLoop(SoundGroup group, const std::string& fileName, int volume, float fadeTime) = 0;
		virtual void StopLoop(SoundGroup group, float fadeTime) = 0;

		// Also changes the loop that is playing
		virtual void SetVolume(SoundGroup group, int volume) = 0;
	};
}
