#include "Editor/PlayMode.h"

#include <utility>

#include "Tyche/Tyche.h"
#include "Tyche/Core/Timer.h"

using namespace tyche;

PlayMode::PlayMode(GameFactory createGame)
	: m_CreateGame{ std::move(createGame) }
{
	Time::GetInstance().SetPaused(true);
}

PlayMode::~PlayMode()
{
	Stop();
	Time::GetInstance().SetPaused(false);
}

void PlayMode::Play(const std::string& scene)
{
	Stop();
	Time::GetInstance().SetPaused(false);
	try
	{
		m_pGame = m_CreateGame(scene);
	}
	catch (...)
	{
		Stop();
		throw;
	}
}

void PlayMode::Stop()
{
	m_pGame.reset();
	Tyche::Reset();
	Time::GetInstance().SetPaused(true);
}
