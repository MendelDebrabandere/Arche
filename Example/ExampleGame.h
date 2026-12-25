#pragma once
#include <glm/vec2.hpp>

#include "Arche/Core/Game.h"
#include "Cellar.h"
#include "Garden.h"

/**
 * The places of the example. Each one leads to the other.
 */
class ExampleGame final : public arche::Game
{
public:
	static constexpr glm::ivec2 Resolution{ 480, 270 };

	ExampleGame();

private:
	Garden m_Garden;
	Cellar m_Cellar;
};
