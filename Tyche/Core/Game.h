#pragma once

namespace tyche
{
	/**
	 * Everything a game makes at its start, such as its scenes. It exists for as long as someone plays.
	 */
	class Game
	{
	public:
		Game() = default;
		virtual ~Game() = default;

		Game(const Game& other) = delete;
		Game(Game&& other) = delete;
		Game& operator=(const Game& other) = delete;
		Game& operator=(Game&& other) = delete;
	};
}
