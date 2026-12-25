#include "Tyche/Core/ServiceLocator.h"

#include "Tyche/Sound/NullSoundSystem.h"
#include "Tyche/Sound/SDLSoundSystem.h"

using namespace tyche;

std::unique_ptr<SoundSystem> ServiceLocator::m_pSoundSystem{};

void ServiceLocator::InitDefault()
{
	RegisterSoundSystem(std::make_unique<SDLSoundSystem>());
}

SoundSystem& ServiceLocator::GetSoundSystem()
{
	static NullSoundSystem silence{};
	return m_pSoundSystem ? *m_pSoundSystem : silence;
}

void ServiceLocator::RegisterSoundSystem(std::unique_ptr<SoundSystem> pSoundSystem)
{
	m_pSoundSystem = std::move(pSoundSystem);
}
