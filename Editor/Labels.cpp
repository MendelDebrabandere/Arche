#include "Editor/Labels.h"

#include <cctype>
#include <typeinfo>

#include "Tyche/Scene/ComponentRegistry.h"

using namespace tyche;

std::string tyche::GetLabel(const std::string& propertyName)
{
	std::string label{ propertyName };
	bool isStart{ true };
	for (char& letter : label)
	{
		if (letter == '_')
			letter = ' ';
		else if (isStart)
			letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
		isStart = letter == ' ';
	}
	return label;
}

std::string tyche::GetLabel(const Component& component)
{
	const std::string name{ ComponentRegistry::GetInstance().FindName(component) };
	if (!name.empty()) return name;

	// Visual Studio calls it "class tyche::RainComponent"
	std::string type{ typeid(component).name() };
	type.erase(0, type.find_last_of(": ") + 1);
	constexpr const char* ending{ "Component" };
	if (type.ends_with(ending))
		type.erase(type.rfind(ending));
	return type;
}

std::string tyche::GetLabel(const GameObject& object)
{
	return object.GetName().empty() ? "Unnamed" : object.GetName();
}
