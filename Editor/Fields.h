#pragma once
#include <optional>
#include <string>

#include "Tyche/Scene/PropertyList.h"

namespace tyche
{
	// Returns true when someone is done typing. The hint shows up while it is empty.
	bool ShowTextField(const char* label, const char* hint, std::string& text);

	// Many lines, with letters that are all as wide. The cursor is how many letters are before it.
	void ShowTextArea(const char* label, std::string& text, int& cursor, const glm::vec2& size, bool isWrapping);

	// The kind of field that fits the value: a color picker, a checkbox, numbers to drag, a list or a text.
	// Returns the new value when someone changes it.
	std::optional<std::string> ShowField(const PropertyList::Property& property);
}
