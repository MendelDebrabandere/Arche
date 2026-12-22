#pragma once
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>

#include "Arche/Sound/SoundSystem.h"

namespace arche
{
	// Loads and plays everything on its own thread, so that the game never waits for a file
	class SDLSoundSystem final : public SoundSystem
	{
	public:
		SDLSoundSystem();
		~SDLSoundSystem() override;
		SDLSoundSystem(const SDLSoundSystem&) = delete;
		SDLSoundSystem(SDLSoundSystem&&) = delete;
		SDLSoundSystem& operator=(const SDLSoundSystem&) = delete;
		SDLSoundSystem& operator=(SDLSoundSystem&&) = delete;

		void PlaySound(SoundGroup group, const std::string& fileName, int volume) override;
		void PlayLoop(SoundGroup group, const std::string& fileName, int volume, float fadeTime) override;
		void StopLoop(SoundGroup group, float fadeTime) override;
		void SetVolume(SoundGroup group, int volume) override;

	private:
		class Mixer;
		using Task = std::function<void(Mixer&)>;

		void AddTask(Task task);
		void RunTasks();

		std::unique_ptr<Mixer> m_pMixer; // Only the thread uses it
		std::queue<Task> m_Tasks{};
		std::mutex m_Mutex{};
		std::condition_variable m_HasChanged{};
		bool m_IsQuitting{};
		std::thread m_Thread{};
	};
}
