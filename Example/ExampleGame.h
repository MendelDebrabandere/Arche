#pragma once
#include <string>
#include <glm/vec2.hpp>

#include "Tyche/Core/Game.h"
#include "Cellar.h"
#include "Garden.h"

/**
 * The places of the example. Each one leads to the other.
 */
class ExampleGame final : public tyche::Game
{
public:
	static constexpr glm::ivec2 Resolution{ 480, 270 };

	static constexpr const char* StartScene{ Garden::SceneFile };

	explicit ExampleGame(const std::string& scene = StartScene);
	// In the garden, in the middle of a conversation
	ExampleGame(const std::string& section, size_t step);

private:
	Garden m_Garden;
	Cellar m_Cellar;
};
