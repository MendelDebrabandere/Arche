#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Tyche/Core/FileWatcher.h"

namespace tyche
{
	class SceneEditor;
	class Texture2D;

	/**
	 * Every file in the data folder. A double click opens a scene here, and any other file in its own program. An image can be
	 * dragged into the viewport.
	 */
	class ContentBrowserPanel final
	{
	public:
		static constexpr const char* Name{ "Content Browser" };
		// What is being dragged. The data is the file, seen from the data folder.
		static constexpr const char* ImagePayload{ "Image" };

		ContentBrowserPanel();
		~ContentBrowserPanel();

		ContentBrowserPanel(const ContentBrowserPanel& other) = delete;
		ContentBrowserPanel(ContentBrowserPanel&& other) = delete;
		ContentBrowserPanel& operator=(const ContentBrowserPanel& other) = delete;
		ContentBrowserPanel& operator=(ContentBrowserPanel&& other) = delete;

		void Show(SceneEditor& editor);

	private:
		enum class Kind { Folder, Scene, Image, Sound, Other };

		struct Item
		{
			std::string File{}; // Seen from the data folder, such as "Places/street.png"
			std::string Label{};
			Kind Type{};
		};

		static Kind GetKind(const std::string& extension);

		void Refresh(SceneEditor& editor);
		void ReadFolder();
		void ShowPath();
		void ShowItem(SceneEditor& editor, const Item& item);
		void Open(SceneEditor& editor, const Item& item);
		// Nullptr when the file isn't a picture after all
		const Texture2D* GetThumbnail(const std::string& file);

		std::string m_Folder{}; // Empty for the data folder itself
		std::vector<Item> m_Items{};
		std::map<std::string, std::shared_ptr<Texture2D>> m_Thumbnails{};
		FileWatcher m_Watcher;
		float m_TimeLeft{};
	};
}
