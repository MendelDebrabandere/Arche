#pragma once
#include <filesystem>

#include "Editor/Document.h"

namespace tyche
{
	/**
	 * Any text file, such as a conversation or a tile map.
	 */
	class TextDocument final : public Document
	{
	public:
		// Throws an error when it isn't text
		explicit TextDocument(const std::string& file);

		void Show() override;

		// The ends of the lines are always \n here, and the file keeps its own
		const std::string& GetText() const { return m_Text; }
		void SetText(const std::string& text) { m_Text = text; }

		bool HasUnsavedChanges() const override { return m_Text != m_SavedText; }
		// Throws an error when another program changed the file, instead of undoing what that did
		void Save() override;
		// What isn't saved yet stays
		void Reload() override;

	private:
		void Read();

		std::filesystem::path m_Path{};
		std::string m_FileText{}; // Exactly what is in the file
		std::string m_SavedText{};
		std::string m_Text{};
		bool m_HasWindowsLines{};
		int m_Cursor{};
	};
}
