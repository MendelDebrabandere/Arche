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

	// How to play a sound this time
	struct SoundDetails
	{
		float Pan{}; // From -1, which is only on the left, to 1
		float Pitch{ 1.f }; // 2 sounds an octave higher, and is over twice as fast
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
		virtual void PlaySound(SoundGroup group, const std::string& fileName, int volume, const SoundDetails& details = {}) = 0;

		// Plays until another loop of this group replaces it, and fades from one to the other.
		// The same file just goes on, with the new volume.
		virtual void PlayLoop(SoundGroup group, const std::string& fileName, int volume, float fadeTime) = 0;
		virtual void StopLoop(SoundGroup group, float fadeTime) = 0;

		// Makes the loops of this group sound as if they come from the other side of a wall. 0 is clear, and 1 is a thick wall.
		// The change is gradual, but fast.
		virtual void SetMuffle(SoundGroup group, float amount) = 0;

		// Also changes the loop that is playing
		virtual void SetVolume(SoundGroup group, int volume) = 0;
	};
}
