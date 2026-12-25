#pragma once
#include <functional>
#include <memory>

#include "Arche/Core/Game.h"

namespace arche
{
	using GameFactory = std::function<std::unique_ptr<Game>()>;

	/**
	 * Before Play, there is a new game in which no time goes by. Play makes another one and lets the time run, so the game
	 * starts with everything that changed in the meantime. Stop throws it away and makes a new one again, so nothing that
	 * happened while playing is left.
	 */
	class PlayMode final
	{
	public:
		explicit PlayMode(GameFactory createGame);
		~PlayMode();

		PlayMode(const PlayMode& other) = delete;
		PlayMode(PlayMode&& other) = delete;
		PlayMode& operator=(const PlayMode& other) = delete;
		PlayMode& operator=(PlayMode&& other) = delete;

		void Play();
		void Stop();
		bool IsPlaying() const { return m_IsPlaying; }

	private:
		void CreateGame();
		void DestroyGame();

		GameFactory m_CreateGame{};
		std::unique_ptr<Game> m_pGame{};
		bool m_IsPlaying{};
	};
}
