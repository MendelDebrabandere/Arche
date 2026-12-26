#include "Editor/DocumentTabs.h"

#include <algorithm>
#include <filesystem>
#include <imgui.h>
#include <imgui_internal.h> // For where the viewport is

#include "Editor/FileKind.h"
#include "Editor/ImageDocument.h"
#include "Editor/SaveQuestion.h"
#include "Editor/SoundDocument.h"
#include "Editor/TextDocument.h"
#include "Editor/ViewportPanel.h"

using namespace tyche;

namespace
{
	constexpr const char* g_CloseQuestion{ "Save File?" };
}

void DocumentTabs::Open(const std::string& file)
{
	const bool isOpen{ std::ranges::any_of(m_pDocuments, [&file](const auto& pDocument) { return pDocument->GetFile() == file; }) };
	if (!isOpen)
		m_pDocuments.push_back(Create(file));
	m_FileToFocus = file;
}

std::unique_ptr<Document> DocumentTabs::Create(const std::string& file)
{
	switch (GetFileKind(file))
	{
	case FileKind::Image: return std::make_unique<ImageDocument>(file);
	case FileKind::Sound: return std::make_unique<SoundDocument>(file);
	default: return std::make_unique<TextDocument>(file);
	}
}

void DocumentTabs::Show()
{
	m_IsFocused = false;
	std::string closed{};
	for (const auto& pDocument : m_pDocuments)
	{
		if (!ShowTab(*pDocument))
			closed = pDocument->GetFile();
	}

	if (!closed.empty())
		Close(closed);
	ShowCloseQuestion();
}

bool DocumentTabs::ShowTab(Document& document)
{
	const std::string& file{ document.GetFile() };
	if (const ImGuiWindow* pViewport{ ImGui::FindWindowByName(ViewportPanel::Name) })
		ImGui::SetNextWindowDockID(pViewport->DockId, ImGuiCond_Appearing);
	if (m_FileToFocus == file)
	{
		ImGui::SetNextWindowFocus();
		m_FileToFocus.clear();
	}

	// ImGui knows the window by what comes after ###
	const std::string title{ std::filesystem::path{ file }.filename().string() + "###" + file };
	ImGuiWindowFlags flags{ ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse };
	if (document.HasUnsavedChanges())
		flags |= ImGuiWindowFlags_UnsavedDocument;

	bool isOpen{ true };
	const bool isVisible{ ImGui::Begin(title.c_str(), &isOpen, flags) };
	m_IsFocused |= ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);
	if (isVisible && isOpen)
		document.Show();
	ImGui::End();
	return isOpen;
}

void DocumentTabs::Close(const std::string& file)
{
	const auto it{ std::ranges::find(m_pDocuments, file, [](const auto& pDocument) { return pDocument->GetFile(); }) };
	if ((*it)->HasUnsavedChanges())
	{
		m_FileToClose = file;
		ImGui::OpenPopup(g_CloseQuestion);
	}
	else
		m_pDocuments.erase(it);
}

void DocumentTabs::ShowCloseQuestion()
{
	const SaveAnswer answer{ ShowSaveQuestion(g_CloseQuestion, m_FileToClose + " has changes that aren't saved yet.") };
	if (answer == SaveAnswer::None || answer == SaveAnswer::Cancel) return;

	const auto it{ std::ranges::find(m_pDocuments, m_FileToClose, [](const auto& pDocument) { return pDocument->GetFile(); }) };
	if (answer == SaveAnswer::Save)
		(*it)->Save();
	m_pDocuments.erase(it);
}

bool DocumentTabs::HasUnsavedChanges() const
{
	return std::ranges::any_of(m_pDocuments, [](const auto& pDocument) { return pDocument->HasUnsavedChanges(); });
}

void DocumentTabs::Save()
{
	for (const auto& pDocument : m_pDocuments)
		pDocument->Save();
}

void DocumentTabs::Reload(const std::string& file)
{
	for (const auto& pDocument : m_pDocuments)
	{
		if (pDocument->GetFile() == file)
			pDocument->Reload();
	}
}
