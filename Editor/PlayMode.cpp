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
	Play([this, &scene] { return m_CreateGame(scene); });
}

void PlayMode::Play(const std::function<std::unique_ptr<Game>()>& createGame)
{
	Stop();
	Time::GetInstance().SetPaused(false);
	try
	{
		m_pGame = createGame();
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
