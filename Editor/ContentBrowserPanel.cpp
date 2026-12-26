#include "Editor/ContentBrowserPanel.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <tuple>
#include <SDL3/SDL_misc.h>
#include <glm/common.hpp>
#include <imgui.h>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Rendering/Texture2D.h"
#include "Editor/IconButton.h"
#include "Editor/ImGuiLayer.h"
#include "Editor/SceneEditor.h"

using namespace tyche;

namespace
{
	// In the size of the text, so that it fits every screen
	float GetTileSize() { return ImGui::GetFontSize() * 6.f; }

	std::string ToString(const std::filesystem::path& path)
	{
		const std::u8string text{ path.generic_u8string() };
		return { text.begin(), text.end() };
	}

	std::filesystem::path ToPath(const std::string& text)
	{
		return std::filesystem::path{ std::u8string{ text.begin(), text.end() } };
	}

	std::string GetFullPath(const std::string& file)
	{
		return ResourceManager::GetInstance().GetFullPath(file);
	}
}

ContentBrowserPanel::ContentBrowserPanel()
	: m_Watcher{ GetFullPath("") }
{
}

ContentBrowserPanel::~ContentBrowserPanel() = default;

void ContentBrowserPanel::Show(SceneEditor& editor)
{
	if (ImGui::Begin(Name))
	{
		Refresh(editor);
		ShowPath();
		ImGui::Separator();

		if (ImGui::BeginChild("Files"))
		{
			const float width{ GetTileSize() + ImGui::GetStyle().ItemSpacing.x };
			const int columns{ std::max(1, static_cast<int>((ImGui::GetContentRegionAvail().x + ImGui::GetStyle().ItemSpacing.x) / width)) };

			// A copy, because opening a folder makes another list
			int column{};
			for (const Item& item : std::vector<Item>{ m_Items })
			{
				if (column > 0)
					ImGui::SameLine();
				ShowItem(editor, item);
				column = (column + 1) % columns;
			}
		}
		ImGui::EndChild();
	}
	ImGui::End();
}

// Files can also change, come and go in another program
void ContentBrowserPanel::Refresh(SceneEditor& editor)
{
	const float deltaTime{ ImGui::GetIO().DeltaTime };
	for (const std::string& file : m_Watcher.GetChanges(deltaTime))
	{
		m_Thumbnails.erase(file);
		try
		{
			ResourceManager::GetInstance().Reload(file);
		}
		catch (const std::exception& error)
		{
			editor.ShowError(error.what());
		}
	}

	m_TimeLeft -= deltaTime;
	if (m_TimeLeft > 0.f) return;

	constexpr float secondsBetween{ 1.f };
	m_TimeLeft = secondsBetween;
	ReadFolder();
}

void ContentBrowserPanel::ReadFolder()
{
	m_Items.clear();
	std::error_code error{};
	for (const auto& entry : std::filesystem::directory_iterator{ ToPath(GetFullPath(m_Folder)), error })
	{
		const std::string name{ ToString(entry.path().filename()) };
		const Kind kind{ entry.is_directory(error) ? Kind::Folder : GetKind(ToString(entry.path().extension())) };
		m_Items.push_back({ m_Folder.empty() ? name : m_Folder + "/" + name, name, kind });
	}

	// The kinds in their own order: folders, then scenes, and so on
	std::ranges::sort(m_Items, {}, [](const Item& item) { return std::tie(item.Type, item.Label); });
}

ContentBrowserPanel::Kind ContentBrowserPanel::GetKind(const std::string& extension)
{
	if (extension == ".scene") return Kind::Scene;
	if (extension == ".png" || extension == ".jpg" || extension == ".bmp") return Kind::Image;
	if (extension == ".wav" || extension == ".ogg" || extension == ".mp3" || extension == ".flac") return Kind::Sound;
	return Kind::Other;
}

// Every folder on the way is a button to go back there
void ContentBrowserPanel::ShowPath()
{
	std::string folder{};
	bool isClicked{ ImGui::SmallButton("Data") };
	std::string clicked{};
	for (const auto& part : ToPath(m_Folder))
	{
		const std::string name{ ToString(part) };
		folder += (folder.empty() ? "" : "/") + name;

		ImGui::SameLine();
		ImGui::TextDisabled(">");
		ImGui::SameLine();
		if (ImGui::SmallButton((name + "##" + folder).c_str()))
		{
			isClicked = true;
			clicked = folder;
		}
	}

	if (isClicked)
	{
		m_Folder = clicked;
		ReadFolder();
	}
}

void ContentBrowserPanel::ShowItem(SceneEditor& editor, const Item& item)
{
	const float size{ GetTileSize() };
	const float margin{ ImGui::GetFontSize() * 0.5f };
	const float textHeight{ ImGui::GetFontSize() * 1.4f };
	const glm::vec2 corner{ ImGui::GetCursorScreenPos().x, ImGui::GetCursorScreenPos().y };

	const bool isOpen{ item.File == editor.GetFile() };
	ImGui::Selectable(("##" + item.File).c_str(), isOpen, ImGuiSelectableFlags_AllowDoubleClick, { size, size + textHeight });
	if (!ImGui::IsItemVisible()) return; // So that a large folder only loads the pictures that are showing

	const bool isDoubleClicked{ ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) };
	ImGui::SetItemTooltip("%s", item.Label.c_str());
	if (item.Type == Kind::Image && !editor.IsLocked() && ImGui::BeginDragDropSource())
	{
		ImGui::SetDragDropPayload(ImagePayload, item.File.c_str(), item.File.size() + 1);
		ImGui::TextUnformatted(item.Label.c_str());
		ImGui::EndDragDropSource();
	}

	const glm::vec2 room{ size - margin * 2.f };
	const Texture2D* pThumbnail{ item.Type == Kind::Image ? GetThumbnail(item.File) : nullptr };
	if (pThumbnail)
	{
		// As large as it fits, and small pixel art only whole times larger
		const glm::vec2 fit{ room / pThumbnail->GetSize() };
		const float scale{ std::min(fit.x, fit.y) };
		const glm::vec2 pictureSize{ glm::max(glm::round(pThumbnail->GetSize() * (scale > 1.f ? glm::floor(scale) : scale)), glm::vec2{ 1.f }) };
		ImGuiLayer::ShowPixelArt(pThumbnail->GetSDLTexture(), glm::round(corner + margin + (room - pictureSize) / 2.f), pictureSize);
	}
	else
	{
		constexpr Icon icons[]{ Icon::Folder, Icon::Scene, Icon::Image, Icon::Sound, Icon::Document };
		const float iconSize{ room.x * 0.7f };
		DrawIcon(icons[static_cast<int>(item.Type)], corner + margin + (room - iconSize) / 2.f, iconSize);
	}

	// A long name ends before the next tile, and the tooltip has all of it
	const float textWidth{ std::min(ImGui::CalcTextSize(item.Label.c_str()).x, size) };
	const ImVec2 text{ glm::round(corner.x + (size - textWidth) / 2.f), corner.y + size };
	const ImVec4 room4{ corner.x, corner.y, corner.x + size, corner.y + size + textHeight };
	ImGui::GetWindowDrawList()->AddText(nullptr, 0.f, text, ImGui::GetColorU32(ImGuiCol_Text), item.Label.c_str(), nullptr, 0.f, &room4);

	if (isDoubleClicked)
		Open(editor, item);
}

void ContentBrowserPanel::Open(SceneEditor& editor, const Item& item)
{
	if (item.Type == Kind::Folder)
	{
		m_Folder = item.File;
		ReadFolder();
	}
	else if (item.Type == Kind::Scene)
	{
		if (!editor.IsLocked())
			editor.Open(item.File);
	}
	else if (!SDL_OpenURL(("file:///" + ToString(std::filesystem::absolute(ToPath(GetFullPath(item.File))))).c_str()))
		editor.ShowError("There is no program to open " + item.Label);
}

const Texture2D* ContentBrowserPanel::GetThumbnail(const std::string& file)
{
	const auto [it, isNew]{ m_Thumbnails.try_emplace(file) };
	if (isNew)
	{
		try
		{
			it->second = ResourceManager::GetInstance().LoadTexture(file);
		}
		catch (const std::exception&)
		{
			// It keeps the icon, and a new version of the file gets another try
		}
	}
	return it->second.get();
}
