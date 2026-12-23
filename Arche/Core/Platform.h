#pragma once
#include <filesystem>
#include <string>

/**
 * What a game needs from the computer it runs on
 */
namespace arche
{
	// Ends the game after this frame, just like closing the window
	void Quit();

	// For when the game can't go on. It also works before the engine starts.
	void ShowError(const std::string& title, const std::string& message);

	// Where the program is, to find its data from anywhere
	std::filesystem::path GetProgramFolder();

	// A folder of the player for the files of this game. It is created when it doesn't exist yet.
	std::filesystem::path GetSaveFolder(const std::string& company, const std::string& game);
}
