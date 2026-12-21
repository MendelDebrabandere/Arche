#pragma once
#include <string>
#include <glm/vec2.hpp>

namespace arche
{
	class SceneManager;

	class Arche final
	{
	public:
		// The game draws at this resolution, and the window shows it as many whole times larger as fits.
		// A low resolution gives crisp pixel art.
		Arche(const std::string& dataPath, const std::string& windowTitle, const glm::ivec2& resolution = { 1280, 800 });
		~Arche();

		Arche(const Arche& other) = delete;
		Arche(Arche&& other) = delete;
		Arche& operator=(const Arche& other) = delete;
		Arche& operator=(Arche&& other) = delete;

		SceneManager* GetSceneManager() const;

		void Run();

	private:
		SceneManager* mpSceneManager;
	};
}