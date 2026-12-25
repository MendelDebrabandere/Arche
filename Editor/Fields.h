#pragma once
#include <optional>
#include <string>

#include "Arche/Scene/PropertyList.h"

namespace arche
{
	// Returns true when someone is done typing. The hint shows up while it is empty.
	bool ShowTextField(const char* label, const char* hint, std::string& text);

	// The kind of field that fits the value: a color picker, a checkbox, numbers to drag, a list or a text.
	// Returns the new value when someone changes it.
	std::optional<std::string> ShowField(const PropertyList::Property& property);
}
