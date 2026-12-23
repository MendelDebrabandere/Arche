#include "Arche/Scene/PropertyList.h"

#include <algorithm>
#include <format>
#include <sstream>
#include <stdexcept>

using namespace arche;

namespace
{
	template <typename... Parts>
	void ReadParts(const std::string& text, Parts&... parts)
	{
		std::istringstream stream{ text };
		(stream >> ... >> parts);
		if (!stream || !(stream >> std::ws).eof())
			throw std::runtime_error("needs " + std::to_string(sizeof...(parts)) + " numbers instead of \"" + text + "\"");
	}
}

std::string arche::ToText(bool value) { return value ? "yes" : "no"; }
std::string arche::ToText(int value) { return std::to_string(value); }
std::string arche::ToText(std::uint32_t value) { return std::to_string(value); }
std::string arche::ToText(float value) { return std::format("{}", value); }
std::string arche::ToText(const std::string& value) { return value; }
std::string arche::ToText(const glm::vec2& value) { return std::format("{} {}", value.x, value.y); }
std::string arche::ToText(const Color& value) { return std::format("{} {} {} {}", value.r, value.g, value.b, value.a); }
std::string arche::ToText(const Rect& value) { return std::format("{} {} {} {}", value.x, value.y, value.w, value.h); }
std::string arche::ToText(const FloatRect& value) { return std::format("{} {} {} {}", value.x, value.y, value.w, value.h); }

std::string arche::ToText(const std::vector<int>& value)
{
	std::string text{};
	for (const int number : value)
		text += (text.empty() ? "" : " ") + std::to_string(number);
	return text;
}

void arche::FromText(const std::string& text, bool& value)
{
	if (text != "yes" && text != "no")
		throw std::runtime_error("needs yes or no instead of \"" + text + "\"");
	value = text == "yes";
}

void arche::FromText(const std::string& text, int& value) { ReadParts(text, value); }
void arche::FromText(const std::string& text, std::uint32_t& value) { ReadParts(text, value); }
void arche::FromText(const std::string& text, float& value) { ReadParts(text, value); }
void arche::FromText(const std::string& text, std::string& value) { value = text; }
void arche::FromText(const std::string& text, glm::vec2& value) { ReadParts(text, value.x, value.y); }
void arche::FromText(const std::string& text, Rect& value) { ReadParts(text, value.x, value.y, value.w, value.h); }
void arche::FromText(const std::string& text, FloatRect& value) { ReadParts(text, value.x, value.y, value.w, value.h); }

void arche::FromText(const std::string& text, Color& value)
{
	int parts[4]{};
	ReadParts(text, parts[0], parts[1], parts[2], parts[3]);
	if (std::ranges::any_of(parts, [](int part) { return part < 0 || part > 255; }))
		throw std::runtime_error("needs a color with numbers from 0 to 255 instead of \"" + text + "\"");

	const auto toByte = [&parts](int index) { return static_cast<std::uint8_t>(parts[index]); };
	value = { toByte(0), toByte(1), toByte(2), toByte(3) };
}

void arche::FromText(const std::string& text, std::vector<int>& value)
{
	std::istringstream stream{ text };
	value.clear();
	for (int number{}; stream >> number;)
		value.push_back(number);
	if (!stream.eof())
		throw std::runtime_error("needs whole numbers instead of \"" + text + "\"");
}

const PropertyList::Property* PropertyList::Find(const std::string& name) const
{
	const auto it{ std::ranges::find(m_Properties, name, &Property::Name) };
	return it == m_Properties.end() ? nullptr : &*it;
}
