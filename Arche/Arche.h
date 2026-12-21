#pragma once
#include <string>

namespace arche
{
	class SceneManager;

	class Arche final
	{
	public:
		Arche(const std::string& dataPath, const std::string& windowTitle);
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