#include "Arche/Sound/SDLSoundSystem.h"

#include <cstdio>
#include <unordered_map>
#include <vector>
#include <SDL.h>
#include <SDL_mixer.h>

#include "Arche/Core/ResourceManager.h"

using namespace arche;

namespace
{
	void PrintError(const std::string& what)
	{
		printf("%s: %s\n", what.c_str(), Mix_GetError());
	}

	int GetMilliseconds(float seconds) { return static_cast<int>(seconds * 1000.f); }

	using SoundPointer = std::shared_ptr<Mix_Chunk>;

	SoundPointer Load(const std::string& fullPath)
	{
		const SoundPointer pSound{ Mix_LoadWAV(fullPath.c_str()), [](Mix_Chunk* pChunk) { Mix_FreeChunk(pChunk); } };
		if (!pSound)
			PrintError("Failed to load the sound " + fullPath);
		return pSound;
	}
}

class SDLSoundSystem::Mixer final
{
public:
	Mixer()
	{
		SDL_Init(SDL_INIT_AUDIO);
		if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) < 0)
			PrintError("Failed to open the sound device");

		constexpr int maxSoundsAtOnce{ 32 };
		Mix_AllocateChannels(maxSoundsAtOnce);
	}

	~Mixer()
	{
		// Nothing can play a file that is gone
		Mix_HaltChannel(-1);
		m_Loops.clear();
		m_EndingLoops.clear();
		m_pSounds.clear();
		Mix_CloseAudio();
		Mix_Quit();
	}

	Mixer(const Mixer&) = delete;
	Mixer(Mixer&&) = delete;
	Mixer& operator=(const Mixer&) = delete;
	Mixer& operator=(Mixer&&) = delete;

	void PlaySound(SoundGroup group, const std::string& fullPath, int volume)
	{
		auto& pSound{ m_pSounds[fullPath] };
		if (!pSound)
			pSound = Load(fullPath);
		if (!pSound) return;

		// With this many sounds at once, nobody misses another one
		const int channel{ Mix_GroupAvailable(-1) };
		if (channel == -1) return;

		// The volume belongs to the channel, so it doesn't change the same sound on another one
		Mix_Volume(channel, GetMixerVolume(group, volume));
		Mix_PlayChannel(channel, pSound.get(), 0);
	}

	// Returns true when this loop is already playing. If not, the old one goes on until the new one is loaded.
	bool RequestLoop(SoundGroup group, const std::string& fullPath, int volume)
	{
		m_RequestedLoops[group] = fullPath;

		const auto it{ m_Loops.find(group) };
		if (it == m_Loops.end() || it->second.FullPath != fullPath) return false;

		it->second.Volume = volume;
		UpdateVolume(group);
		return true;
	}

	void StartLoop(SoundGroup group, const std::string& fullPath, const SoundPointer& pSound, int volume, int fadeTime)
	{
		// The game can have changed its mind while this one was loading
		if (m_RequestedLoops[group] != fullPath || RequestLoop(group, fullPath, volume)) return;
		StopLoop(group, fadeTime);
		m_RequestedLoops[group] = fullPath;

		Loop loop{ .FullPath = fullPath, .pSound = pSound, .Volume = volume };
		loop.Channel = Mix_GroupAvailable(-1);
		if (!loop.pSound || loop.Channel == -1) return;

		// The fade uses the volume of the channel, so the volume of a loop belongs to its sound
		Mix_Volume(loop.Channel, MIX_MAX_VOLUME);
		constexpr int forever{ -1 };
		const Loop& newLoop{ m_Loops[group] = std::move(loop) };
		UpdateVolume(group);
		Mix_FadeInChannel(newLoop.Channel, newLoop.pSound.get(), forever, fadeTime);
	}

	void StopLoop(SoundGroup group, int fadeTime)
	{
		// Loops are long, so they don't stay in memory once they have faded out
		std::erase_if(m_EndingLoops, [](const Loop& loop) { return !IsPlaying(loop); });
		m_RequestedLoops.erase(group);

		const auto it{ m_Loops.find(group) };
		if (it == m_Loops.end()) return;

		// A loop that was only just going to fade in is still silent, and can't fade out
		const bool isFading{ Mix_FadeOutChannel(it->second.Channel, fadeTime) > 0 };
		if (!isFading)
			Mix_HaltChannel(it->second.Channel);
		m_EndingLoops.push_back(std::move(it->second));
		m_Loops.erase(it);
	}

	void SetVolume(SoundGroup group, int volume)
	{
		m_GroupVolumes[group] = volume;
		UpdateVolume(group);
	}

private:
	struct Loop
	{
		std::string FullPath{};
		SoundPointer pSound{};
		int Channel{};
		int Volume{};
	};

	// Another sound can be using the channel already
	static bool IsPlaying(const Loop& loop)
	{
		return Mix_Playing(loop.Channel) && Mix_GetChunk(loop.Channel) == loop.pSound.get();
	}

	int GetMixerVolume(SoundGroup group, int volume) const
	{
		const auto it{ m_GroupVolumes.find(group) };
		const int groupVolume{ it == m_GroupVolumes.end() ? 100 : it->second };
		return MIX_MAX_VOLUME * volume * groupVolume / (100 * 100);
	}

	void UpdateVolume(SoundGroup group)
	{
		const auto it{ m_Loops.find(group) };
		if (it != m_Loops.end())
			Mix_VolumeChunk(it->second.pSound.get(), GetMixerVolume(group, it->second.Volume));
	}

	std::unordered_map<std::string, SoundPointer> m_pSounds{};
	std::unordered_map<SoundGroup, std::string> m_RequestedLoops{};
	std::unordered_map<SoundGroup, Loop> m_Loops{};
	std::vector<Loop> m_EndingLoops{};
	std::unordered_map<SoundGroup, int> m_GroupVolumes{};
};

SDLSoundSystem::SDLSoundSystem()
	: m_pMixer{ std::make_unique<Mixer>() }
{
}

SDLSoundSystem::~SDLSoundSystem()
{
	// They give each other tasks, so both have to stop before one of them is gone
	m_LoadingThread.Stop();
	m_PlayingThread.Stop();
}

void SDLSoundSystem::PlaySound(SoundGroup group, const std::string& fileName, int volume)
{
	m_PlayingThread.Add([this, group, fullPath = ResourceManager::GetInstance().GetFullPath(fileName), volume] { m_pMixer->PlaySound(group, fullPath, volume); });
}

void SDLSoundSystem::PlayLoop(SoundGroup group, const std::string& fileName, int volume, float fadeTime)
{
	const std::string fullPath{ ResourceManager::GetInstance().GetFullPath(fileName) };
	m_PlayingThread.Add([this, group, fullPath, volume, fadeTime]
		{
			if (m_pMixer->RequestLoop(group, fullPath, volume)) return;

			m_LoadingThread.Add([this, group, fullPath, volume, fadeTime]
				{
					const SoundPointer pSound{ Load(fullPath) };
					m_PlayingThread.Add([this, group, fullPath, pSound, volume, fadeTime]
						{
							m_pMixer->StartLoop(group, fullPath, pSound, volume, GetMilliseconds(fadeTime));
						});
				});
		});
}

void SDLSoundSystem::StopLoop(SoundGroup group, float fadeTime)
{
	m_PlayingThread.Add([this, group, fadeTime] { m_pMixer->StopLoop(group, GetMilliseconds(fadeTime)); });
}

void SDLSoundSystem::SetVolume(SoundGroup group, int volume)
{
	m_PlayingThread.Add([this, group, volume] { m_pMixer->SetVolume(group, volume); });
}
