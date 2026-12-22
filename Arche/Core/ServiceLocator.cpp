#include "Arche/Core/ServiceLocator.h"

#include "Arche/Sound/NullSoundSystem.h"
#include "Arche/Sound/SDLSoundSystem.h"

using namespace arche;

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
