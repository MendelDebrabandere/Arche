#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Editor/Document.h"

namespace tyche
{
	/**
	 * Every file that is open. They start as tabs next to the viewport, and can go anywhere from there.
	 */
	class DocumentTabs final
	{
	public:
		// Goes to its tab when it is open already. Throws an error when the editor can't show it.
		void Open(const std::string& file);
		// Throws an error when someone closes a file and it can't be saved
		void Show();
		bool IsFocused() const { return m_IsFocused; }

		bool HasUnsavedChanges() const;
		// These throw an error when one of them doesn't work
		void Save();
		void Reload(const std::string& file);

	private:
		static std::unique_ptr<Document> Create(const std::string& file);
		// Returns false when someone closes it
		bool ShowTab(Document& document);
		void ShowCloseQuestion();
		void Close(const std::string& file);

		std::vector<std::unique_ptr<Document>> m_pDocuments{};
		std::string m_FileToFocus{};
		std::string m_FileToClose{}; // While asking what to do with its changes
		bool m_IsFocused{};
	};
}
