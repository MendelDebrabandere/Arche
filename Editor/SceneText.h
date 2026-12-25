#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "Tyche/Scene/GameObject.h"

namespace tyche
{
	// One value in a scene file
	struct PropertyPath
	{
		static constexpr const char* Name{ "name" }; // The property for what comes after "object"

		SceneSource Object{};
		std::string Component{}; // Empty for a property of the object itself
		std::string Property{};

		bool operator==(const PropertyPath& other) const = default;
	};

	/**
	 * A scene file as lines of text. A change leaves every other line alone, so comments, empty lines and the order of
	 * everything stay as someone wrote them. Every object keeps its own number, also when others before it are gone.
	 */
	class SceneText final
	{
	public:
		struct Line
		{
			std::string Text{}; // Without the end of the line
			std::optional<size_t> ObjectId{}; // Only for a line where an object starts
		};

		// The lines of an object with everything below it, and where they go
		struct Block
		{
			size_t Start{};
			std::vector<Line> Lines{};
		};

		explicit SceneText(const std::filesystem::path& file);

		std::string GetText() const;
		// The number of every object, from the first in the file to the last
		std::vector<size_t> GetObjectIds() const;

		// Returns what it was, or nothing when the file didn't have it yet. Setting nothing takes the line out again.
		std::optional<std::string> SetValue(const PropertyPath& path, const std::optional<std::string>& value);

		// These only make a block, and Insert puts it in the file
		Block CreateObject(const std::vector<std::string>& lines);
		Block CopyObject(size_t id);
		Block GetObject(size_t id) const;

		void Insert(const Block& block);
		void Remove(const Block& block);

		bool HasChanges() const { return GetText() != m_SavedText; }
		// True when another program changed the file after this was read or saved
		bool IsOutdated() const;
		// Throws an error when it is outdated, instead of undoing what the other program did
		void Save();

	private:
		void SetNewIds(Block& block);
		size_t FindObject(size_t id) const;
		size_t FindComponent(size_t objectLine, const std::string& component) const;

		std::filesystem::path m_File{};
		std::string m_SavedText{};
		std::vector<Line> m_Lines{};
		std::string m_LineEnd{ "\n" };
		size_t m_NextId{};
	};
}
