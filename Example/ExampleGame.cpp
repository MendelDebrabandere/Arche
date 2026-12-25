#include "ExampleGame.h"

ExampleGame::ExampleGame(const std::string& scene)
	: m_Garden{ [this] { m_Cellar.Enter(); } }
	, m_Cellar{ [this] { m_Garden.Enter(); } }
{
	if (scene == Cellar::SceneFile)
		m_Cellar.Enter();
	else
		m_Garden.Enter();
}
