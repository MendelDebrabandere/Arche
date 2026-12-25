#include "Editor/PlayMode.h"

#include <utility>

#include "Arche/Arche.h"
#include "Arche/Core/Timer.h"

using namespace arche;

PlayMode::PlayMode(GameFactory createGame)
	: m_CreateGame{ std::move(createGame) }
{
	CreateGame();
}

PlayMode::~PlayMode()
{
	DestroyGame();
}

void PlayMode::Play()
{
	if (m_IsPlaying) return;

	m_IsPlaying = true;
	DestroyGame();
	CreateGame();
	Time::GetInstance().SetPaused(false);
}

void PlayMode::Stop()
{
	if (!m_IsPlaying) return;

	m_IsPlaying = false;
	DestroyGame();
	CreateGame();
}

void PlayMode::CreateGame()
{
	m_pGame = m_CreateGame();
	Time::GetInstance().SetPaused(true);
}

void PlayMode::DestroyGame()
{
	m_pGame.reset();
	Arche::Reset();
}
