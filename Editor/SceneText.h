#pragma once
#include <filesystem>
#include <string>
#include <vector>

#include "Editor/EditHistory.h"

namespace tyche
{
	/**
	 * A scene file as lines of text. It changes one value and leaves every other line alone, so comments, empty lines and the
	 * order of everything stay as someone wrote them.
	 */
	class SceneText final
	{
	public:
		explicit SceneText(const std::filesystem::path& file);

		// Adds a line when the file doesn't have this property yet
		void Set(const PropertyPath& path, const std::string& value);

		// Throws an error when another program changed the file in the meantime, instead of undoing that
		void Save();

	private:
		size_t FindObject(size_t index) const;
		size_t FindComponent(size_t objectLine, const std::string& component) const;

		std::filesystem::path m_File{};
		std::string m_SavedText{};
		std::vector<std::string> m_Lines{}; // Without the ends of the lines
		std::string m_LineEnd{ "\n" };
	};
}
