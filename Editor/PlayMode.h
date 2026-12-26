#pragma once
#include <functional>
#include <memory>
#include <string>

#include "Tyche/Core/Game.h"

namespace tyche
{
	// Makes a game that starts in this scene, such as "garden.scene"
	using GameFactory = std::function<std::unique_ptr<Game>(const std::string& scene)>;

	/**
	 * Play makes a new game and lets the time run. Stop throws it away with everything that happened in it.
	 * The rest of the time there is no game, so its code never runs while someone edits.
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

		// All of these remove every scene. When the game can't start, its error comes out of Play and nothing is playing.
		void Play(const std::string& scene);
		// For a game that starts somewhere else
		void Play(const std::function<std::unique_ptr<Game>()>& createGame);
		void Stop();
		bool IsPlaying() const { return m_pGame != nullptr; }

	private:
		GameFactory m_CreateGame{};
		std::unique_ptr<Game> m_pGame{};
	};
}
