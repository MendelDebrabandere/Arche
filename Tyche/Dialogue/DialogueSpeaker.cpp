#include "Tyche/Dialogue/DialogueSpeaker.h"

#include "Tyche/Rendering/Texture2D.h"

using namespace tyche;

glm::ivec2 DialoguePortrait::GetFaceSize() const
{
	constexpr int columns{ 3 }; // Rest, talk and blink
	const glm::ivec2 sheetSize{ pFaces->GetSize() };
	return { sheetSize.x / columns, sheetSize.y / static_cast<int>(Expressions.size()) };
}
