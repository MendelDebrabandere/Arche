#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "Arche/Scene/GameObject.h"

namespace arche
{
	// One value in a scene file. It stays right when the object itself is made again.
	struct PropertyPath
	{
		SceneSource Object{};
		std::string Component{}; // Empty for a property of the object itself
		std::string Property{};

		auto operator<=>(const PropertyPath& other) const = default;
	};

	/**
	 * Remembers every change as a command: which value, what it was and what it became. Undo puts the first one back, and
	 * redo the second one. That works for everything that has properties, because each value is a text.
	 */
	class EditHistory final
	{
	public:
		struct Value
		{
			std::string Saved{};
			std::string Current{};
		};

		// The function changes the value in the scene
		explicit EditHistory(const std::function<void(const PropertyPath&, const std::string&)>& apply);

		// Many changes of the same value are one step, until EndStep. Otherwise dragging would be a hundred steps.
		void Change(const PropertyPath& path, const std::string& before, const std::string& after);
		void EndStep();

		void Undo();
		void Redo();
		bool CanUndo() const { return m_Count > 0; }
		bool CanRedo() const { return m_Count < m_Steps.size(); }

		// Everything that was ever changed
		const std::map<PropertyPath, Value>& GetValues() const { return m_Values; }
		bool HasUnsavedChanges() const;
		void MarkSaved();
		// Does what isn't saved once more, for a scene that was just loaded from this file
		void Reapply(const std::filesystem::path& file) const;

	private:
		struct Step
		{
			PropertyPath Path{};
			std::string Before{};
			std::string After{};
		};

		void Set(const PropertyPath& path, const std::string& value);

		std::function<void(const PropertyPath&, const std::string&)> m_Apply{};
		std::vector<Step> m_Steps{};
		size_t m_Count{}; // How many steps are done. Those after it are undone.
		bool m_IsStepOpen{};
		std::map<PropertyPath, Value> m_Values{};
	};
}
