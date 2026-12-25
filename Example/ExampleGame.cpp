#include "ExampleGame.h"

ExampleGame::ExampleGame()
	: m_Garden{ [this] { m_Cellar.Enter(); } }
	, m_Cellar{ [this] { m_Garden.Enter(); } }
{
	m_Garden.Enter();
}
