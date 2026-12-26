#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Editor/FileKind.h"

namespace tyche
{
	class DocumentTabs;
	class SceneEditor;
	class Texture2D;

	/**
	 * Every file in the data folder. A double click opens a scene in the viewport, and any other file in a tab of its own.
	 * An image can be dragged into the viewport.
	 */
	class ContentBrowserPanel final
	{
	public:
		static constexpr const char* Name{ "Content Browser" };
		// What is being dragged. The data is the file, seen from the data folder.
		static constexpr const char* ImagePayload{ "Image" };

		// The folder to start in, seen from the data folder
		explicit ContentBrowserPanel(const std::string& folder) : m_Folder{ folder } {}

		void Show(SceneEditor& editor, DocumentTabs& documents);
		// The next time it shows this file, it reads it again
		void Forget(const std::string& file) { m_Thumbnails.erase(file); }

	private:
		struct Item
		{
			std::string File{}; // Seen from the data folder, such as "Places/street.png"
			std::string Label{};
			FileKind Kind{};
		};

		void Refresh();
		void ReadFolder();
		void ShowPath();
		void ShowItem(SceneEditor& editor, DocumentTabs& documents, const Item& item);
		void Open(SceneEditor& editor, DocumentTabs& documents, const Item& item);
		// Nullptr when the file isn't a picture after all
		const Texture2D* GetThumbnail(const std::string& file);

		std::string m_Folder{}; // Empty for the data folder itself
		std::vector<Item> m_Items{};
		std::map<std::string, std::shared_ptr<Texture2D>> m_Thumbnails{};
		float m_TimeLeft{};
	};
}
