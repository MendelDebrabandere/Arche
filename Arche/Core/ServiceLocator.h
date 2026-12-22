#pragma once
#include <memory>

namespace arche
{
	class SoundSystem;

	class ServiceLocator final
	{
	public:
		ServiceLocator() = delete;

		static void InitDefault();
		static SoundSystem& GetSoundSystem();
		// Without one, the game is silent
		static void RegisterSoundSystem(std::unique_ptr<SoundSystem> pSoundSystem);

	private:
		static std::unique_ptr<SoundSystem> m_pSoundSystem;
	};
}
