#include "Tyche/Sound/SDLSoundSystem.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <unordered_map>
#include <vector>
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Sound/MuffleFilter.h"

using namespace tyche;

namespace
{
	void PrintError(const std::string& what)
	{
		printf("%s: %s\n", what.c_str(), SDL_GetError());
	}

	int GetMilliseconds(float seconds) { return static_cast<int>(seconds * 1000.f); }

	struct SoundDestroyer
	{
		void operator()(MIX_Audio* pSound) const { MIX_DestroyAudio(pSound); }
		void operator()(MIX_AudioDecoder* pDecoder) const { MIX_DestroyAudioDecoder(pDecoder); }
	};
	using SoundPointer = std::unique_ptr<MIX_Audio, SoundDestroyer>;
}

class SDLSoundSystem::Mixer final
{
public:
	Mixer()
	{
		if (MIX_Init())
			m_pMixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
		if (!m_pMixer)
		{
			PrintError("Failed to open the sound device");
			return;
		}

		for (Voice& voice : m_Voices)
			voice.pTrack = MIX_CreateTrack(m_pMixer);
	}

	~Mixer()
	{
		// The tracks go together with the mixer
		MIX_DestroyMixer(m_pMixer);
		m_pSounds.clear();
		MIX_Quit();
	}

	Mixer(const Mixer&) = delete;
	Mixer(Mixer&&) = delete;
	Mixer& operator=(const Mixer&) = delete;
	Mixer& operator=(Mixer&&) = delete;

	void PlaySound(SoundGroup group, const std::string& fullPath, int volume, const SoundDetails& details)
	{
		// With this many sounds at once, nobody misses another one
		Voice* pVoice{ FindFreeVoice() };
		if (!pVoice) return;

		// A sound with its own pitch only exists for this one time
		SoundPointer pChanged{};
		auto& pSound{ details.Pitch == 1.f ? m_pSounds[fullPath] : pChanged };
		if (!pSound)
			pSound = Decode(fullPath, details.Pitch);
		if (!pSound) return;

		// The track keeps the sound for as long as it needs it
		Prepare(*pVoice, pSound.get(), details.Pan);
		MIX_SetTrackGain(pVoice->pTrack, GetGain(group, volume));
		MIX_PlayTrack(pVoice->pTrack, 0);
	}

	void PlayLoop(SoundGroup group, const std::string& fullPath, int volume, int fadeTime)
	{
		const auto it{ m_Loops.find(group) };
		if (it != m_Loops.end() && it->second.FullPath == fullPath)
		{
			it->second.Volume = volume;
			UpdateVolume(group);
			return;
		}

		// Loops are long, so they stay compressed and are read while they play
		const SoundPointer pSound{ MIX_LoadAudio(m_pMixer, fullPath.c_str(), false) };
		if (!pSound)
			PrintError("Failed to load the loop " + fullPath);
		StopLoop(group, fadeTime);
		Voice* pVoice{ FindFreeVoice() };
		if (!pSound || !pVoice) return;

		Prepare(*pVoice, pSound.get(), 0.f);
		m_Loops[group] = { .FullPath = fullPath, .pVoice = pVoice, .Volume = volume, .FadeTime = fadeTime };
		UpdateVolume(group);
		pVoice->Muffle = m_Muffles[group];
		MIX_SetTrackCookedCallback(pVoice->pTrack, ApplyMuffle, pVoice);

		constexpr int forever{ -1 };
		const SDL_PropertiesID options{ SDL_CreateProperties() };
		SDL_SetNumberProperty(options, MIX_PROP_PLAY_LOOPS_NUMBER, forever);
		SDL_SetNumberProperty(options, MIX_PROP_PLAY_FADE_IN_MILLISECONDS_NUMBER, fadeTime);
		MIX_PlayTrack(pVoice->pTrack, options);
		SDL_DestroyProperties(options);
	}

	void StopLoop(SoundGroup group, int fadeTime)
	{
		const auto it{ m_Loops.find(group) };
		if (it == m_Loops.end()) return;

		MIX_Track* pTrack{ it->second.pVoice->pTrack };
		MIX_LockMixer(m_pMixer);

		// Fading out starts at the full volume, so a loop that was still fading in has to become that quiet first
		const Sint64 fadeInLeft{ MIX_GetTrackFadeFrames(pTrack) };
		if (fadeInLeft > 0)
		{
			const auto fadeInLength{ static_cast<float>(MIX_TrackMSToFrames(pTrack, it->second.FadeTime)) };
			MIX_SetTrackGain(pTrack, MIX_GetTrackGain(pTrack) * (1.f - static_cast<float>(fadeInLeft) / fadeInLength));
		}
		MIX_StopTrack(pTrack, MIX_TrackMSToFrames(pTrack, fadeTime));

		MIX_UnlockMixer(m_pMixer);
		m_Loops.erase(it);
	}

	void SetMuffle(SoundGroup group, float amount)
	{
		m_Muffles[group] = amount;

		const auto it{ m_Loops.find(group) };
		if (it != m_Loops.end())
			it->second.pVoice->Muffle = amount;
	}

	void SetVolume(SoundGroup group, int volume)
	{
		m_GroupVolumes[group] = volume;
		UpdateVolume(group);
	}

private:
	// Plays one sound at a time
	struct Voice
	{
		MIX_Track* pTrack{};
		MuffleFilter Filter{};
		std::atomic<float> Muffle{}; // SDL uses it on yet another thread
	};

	struct Loop
	{
		std::string FullPath{};
		Voice* pVoice{};
		int Volume{};
		int FadeTime{};
	};

	// The result has the format of the mixer. A track can change the pitch or the format too, but as of SDL_mixer 3.2.6
	// that leaves a gap of a few samples close to the start, which sounds like a click.
	SoundPointer Decode(const std::string& fullPath, float pitch) const
	{
		const std::unique_ptr<MIX_AudioDecoder, SoundDestroyer> pDecoder{ MIX_CreateAudioDecoder(fullPath.c_str(), 0) };
		if (!pDecoder)
		{
			PrintError("Failed to load the sound " + fullPath);
			return nullptr;
		}

		SDL_AudioSpec format{};
		MIX_GetMixerFormat(m_pMixer, &format);
		format.channels = 2;

		// With fewer samples for each second, it is over sooner and sounds higher
		SDL_AudioSpec stretchedFormat{ format };
		stretchedFormat.freq = static_cast<int>(static_cast<float>(format.freq) / pitch);

		std::vector<float> samples{};
		std::array<float, 4096> part{};
		int byteCount{};
		while ((byteCount = MIX_DecodeAudio(pDecoder.get(), part.data(), static_cast<int>(sizeof(part)), &stretchedFormat)) > 0)
			samples.insert(samples.end(), part.begin(), part.begin() + byteCount / static_cast<int>(sizeof(float)));

		return SoundPointer{ MIX_LoadRawAudio(m_pMixer, samples.data(), samples.size() * sizeof(float), &format) };
	}

	Voice* FindFreeVoice()
	{
		const auto it{ std::ranges::find_if(m_Voices, [](const Voice& voice) { return voice.pTrack && !MIX_TrackPlaying(voice.pTrack); }) };
		return it == m_Voices.end() ? nullptr : &*it;
	}

	// Nothing of what it played before is left after this
	static void Prepare(Voice& voice, MIX_Audio* pSound, float pan)
	{
		MIX_SetTrackCookedCallback(voice.pTrack, nullptr, nullptr);
		voice.Filter = {};

		const MIX_StereoGains gains{ std::min(1.f - pan, 1.f), std::min(1.f + pan, 1.f) };
		MIX_SetTrackStereo(voice.pTrack, &gains);
		MIX_SetTrackAudio(voice.pTrack, pSound);
	}

	static void SDLCALL ApplyMuffle(void* pData, MIX_Track*, const SDL_AudioSpec* pFormat, float* pSamples, int count)
	{
		Voice& voice{ *static_cast<Voice*>(pData) };
		voice.Filter.Apply({ pSamples, static_cast<size_t>(count) }, static_cast<float>(pFormat->freq), voice.Muffle);
	}

	float GetGain(SoundGroup group, int volume) const
	{
		const auto it{ m_GroupVolumes.find(group) };
		const int groupVolume{ it == m_GroupVolumes.end() ? 100 : it->second };
		return static_cast<float>(volume * groupVolume) / (100.f * 100.f);
	}

	void UpdateVolume(SoundGroup group)
	{
		const auto it{ m_Loops.find(group) };
		if (it != m_Loops.end())
			MIX_SetTrackGain(it->second.pVoice->pTrack, GetGain(group, it->second.Volume));
	}

	MIX_Mixer* m_pMixer{};
	std::array<Voice, 32> m_Voices{};
	std::unordered_map<std::string, SoundPointer> m_pSounds{};
	std::unordered_map<SoundGroup, Loop> m_Loops{};
	std::unordered_map<SoundGroup, int> m_GroupVolumes{};
	std::unordered_map<SoundGroup, float> m_Muffles{};
};

SDLSoundSystem::SDLSoundSystem()
	: m_pMixer{ std::make_unique<Mixer>() }
{
}

SDLSoundSystem::~SDLSoundSystem() = default;

void SDLSoundSystem::PlaySound(SoundGroup group, const std::string& fileName, int volume, const SoundDetails& details)
{
	m_Thread.Add([this, group, fullPath = ResourceManager::GetInstance().GetFullPath(fileName), volume, details] { m_pMixer->PlaySound(group, fullPath, volume, details); });
}

void SDLSoundSystem::PlayLoop(SoundGroup group, const std::string& fileName, int volume, float fadeTime)
{
	m_Thread.Add([this, group, fullPath = ResourceManager::GetInstance().GetFullPath(fileName), volume, fadeTime]
		{
			m_pMixer->PlayLoop(group, fullPath, volume, GetMilliseconds(fadeTime));
		});
}

void SDLSoundSystem::StopLoop(SoundGroup group, float fadeTime)
{
	m_Thread.Add([this, group, fadeTime] { m_pMixer->StopLoop(group, GetMilliseconds(fadeTime)); });
}

void SDLSoundSystem::SetMuffle(SoundGroup group, float amount)
{
	m_Thread.Add([this, group, amount] { m_pMixer->SetMuffle(group, amount); });
}

void SDLSoundSystem::SetVolume(SoundGroup group, int volume)
{
	m_Thread.Add([this, group, volume] { m_pMixer->SetVolume(group, volume); });
}
