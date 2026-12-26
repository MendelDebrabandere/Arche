#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <glm/vec2.hpp>

#include "Tyche/Rendering/Color.h"

namespace tyche
{
	class Texture2D;

	// How a portrait moves when its face changes
	enum class PortraitMotion
	{
		Hop,
		Shake, // Such as for a shock
		Sink // Slowly down and up again, such as for a sigh
	};

	struct DialoguePortrait
	{
		std::shared_ptr<Texture2D> pBody{}; // Optional, for when the faces only cover part of the portrait
		std::shared_ptr<Texture2D> pFaces{}; // Optional, a row for each expression, with the columns rest, talk and blink
		std::shared_ptr<Texture2D> pHalfOpenFaces{}; // Optional, the same rows with the mouth half open, for smoother talking
		glm::ivec2 FacePosition{}; // Where the face goes on the body
		std::vector<std::string> Expressions{};
		std::unordered_map<std::string, PortraitMotion> Motions{}; // For each expression. It hops for the ones that aren't here.
		bool IsOnLeft{};
		bool CanBlink{ true };

		// Of one face. It needs a picture with faces.
		glm::ivec2 GetFaceSize() const;
	};

	// Short sounds that play while the text types itself. The same letter always has the same sound.
	struct DialogueVoice
	{
		std::vector<std::string> Files{};
		int Volume{ 100 };
	};

	struct DialogueSpeaker
	{
		std::string Name{};
		Color TextColor{};
		Color Accent{}; // For the name plate and the edge of the text box
		std::shared_ptr<DialoguePortrait> pPortrait{}; // Optional
		bool IsThinking{}; // Thinking doesn't move the mouth
		DialogueVoice Voice{}; // Optional
	};
}
