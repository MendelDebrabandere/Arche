#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <type_traits>
#include <typeindex>
#include <vector>
#include <glm/vec2.hpp>

#include "Tyche/Core/Rect.h"
#include "Tyche/Rendering/Color.h"

namespace tyche
{
	// Every kind of value that a property can have. Reading throws an error when the text is something else.
	std::string ToText(bool value);
	std::string ToText(int value);
	std::string ToText(std::uint32_t value);
	std::string ToText(float value);
	std::string ToText(const std::string& value);
	std::string ToText(const glm::vec2& value);
	std::string ToText(const Color& value);
	std::string ToText(const Rect& value);
	std::string ToText(const FloatRect& value);
	std::string ToText(const std::vector<int>& value);

	void FromText(const std::string& text, bool& value);
	void FromText(const std::string& text, int& value);
	void FromText(const std::string& text, std::uint32_t& value);
	void FromText(const std::string& text, float& value);
	void FromText(const std::string& text, std::string& value);
	void FromText(const std::string& text, glm::vec2& value);
	void FromText(const std::string& text, Color& value);
	void FromText(const std::string& text, Rect& value);
	void FromText(const std::string& text, FloatRect& value);
	void FromText(const std::string& text, std::vector<int>& value);

	/**
	 * What can be changed about a component, each with a name and its value as text.
	 * A component describes itself once, and then it can be loaded, saved or shown on the screen.
	 */
	class PropertyList final
	{
	public:
		struct Property
		{
			std::string Name{};
			std::string Text{};
			std::function<void(const std::string& text)> Set{};
			std::type_index Type{ typeid(void) }; // Of the value itself, for a tool that shows the right kind of field
			std::vector<std::string> Choices{}; // Not empty when only these texts are allowed
		};

		template <typename T>
		void Add(const std::string& name, T& value)
		{
			Add<T>(name, value, [&value](const T& newValue) { value = newValue; });
		}

		// For when more has to happen than changing the value
		template <typename T>
		void Add(const std::string& name, const T& value, const std::type_identity_t<std::function<void(const T&)>>& set)
		{
			m_Properties.push_back({ name, ToText(value), [set](const std::string& text)
				{
					T newValue{};
					FromText(text, newValue);
					set(newValue);
				}, typeid(T) });
		}

		// One text out of a few
		void AddChoice(const std::string& name, const std::string& value, const std::vector<std::string>& choices, const std::function<void(const std::string&)>& set)
		{
			m_Properties.push_back({ name, value, set, typeid(std::string), choices });
		}

		const std::vector<Property>& GetAll() const { return m_Properties; }
		// Returns nullptr when there is no property with this name
		const Property* Find(const std::string& name) const;

	private:
		std::vector<Property> m_Properties{};
	};
}
