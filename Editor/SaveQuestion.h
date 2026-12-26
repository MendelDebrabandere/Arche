#pragma once
#include <string>

namespace tyche
{
	enum class SaveAnswer { None, Save, DontSave, Cancel };

	// Asks what to do with changes before they are gone. Open it with ImGui::OpenPopup and the same title.
	SaveAnswer ShowSaveQuestion(const char* title, const std::string& text);
}
