#pragma once
#include <string>

namespace tyche
{
	/**
	 * A file that is open in a tab of its own. Each kind of file has its own class for what is in the tab.
	 */
	class Document
	{
	public:
		// The file, seen from the data folder
		explicit Document(const std::string& file) : m_File{ file } {}
		virtual ~Document() = default;

		Document(const Document& other) = delete;
		Document(Document&& other) = delete;
		Document& operator=(const Document& other) = delete;
		Document& operator=(Document&& other) = delete;

		virtual void Show() = 0;

		virtual bool HasUnsavedChanges() const { return false; }
		virtual void Save() {}
		// Another program changed the file
		virtual void Reload() {}

		const std::string& GetFile() const { return m_File; }

	private:
		std::string m_File{};
	};
}
