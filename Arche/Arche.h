#pragma once
#include <string>
#include <glm/vec2.hpp>

struct SDL_Window;

namespace arche
{
	enum class Output
	{
		Window,
		Texture // The window stays empty, and someone else shows what the game draws. See Renderer::GetScreen.
	};

	class Arche final
	{
	public:
		// The game draws at this resolution, and the window shows it as many whole times larger as fits.
		// A low resolution gives crisp pixel art.
		Arche(const std::string& dataPath, const std::string& windowTitle, const glm::ivec2& resolution = { 1280, 800 }, Output output = Output::Window);
		~Arche();

		Arche(const Arche& other) = delete;
		Arche(Arche&& other) = delete;
		Arche& operator=(const Arche& other) = delete;
		Arche& operator=(Arche&& other) = delete;

		// Until the player closes the window
		void Run();

		// The parts of a frame, for a program with its own loop. This one returns false once the game has to end.
		bool BeginFrame();
		void Update();
		void Render() const;

		// Lets go of everything the game made, so that another one can start
		static void Reset();

		SDL_Window* GetWindow() const { return m_pWindow; }

	private:
		SDL_Window* m_pWindow{};
		float m_Lag{}; // The time that the fixed updates still have to catch up with
	};
}