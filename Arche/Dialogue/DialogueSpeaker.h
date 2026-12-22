#pragma once
#include <memory>
#include <string>
#include <vector>
#include <SDL_pixels.h>
#include <glm/vec2.hpp>

namespace arche
{
	class Texture2D;

	struct DialoguePortrait
	{
		std::shared_ptr<Texture2D> pBody{}; // Optional, for when the faces only cover part of the portrait
		std::shared_ptr<Texture2D> pFaces{}; // A row for each expression, with the columns rest, talk and blink
		std::shared_ptr<Texture2D> pHalfOpenFaces{}; // Optional, the same rows with the mouth half open, for smoother talking
		glm::ivec2 FacePosition{}; // Where the face goes on the body
		std::vector<std::string> Expressions{};
		bool IsOnLeft{};
		bool CanBlink{ true };
	};

	struct DialogueSpeaker
	{
		std::string Name{};
		SDL_Color TextColor{};
		std::shared_ptr<DialoguePortrait> pPortrait{}; // Optional
		bool IsThinking{}; // Thinking doesn't move the mouth
	};
}
