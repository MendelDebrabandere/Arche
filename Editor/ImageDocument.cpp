#include "Editor/ImageDocument.h"

#include <algorithm>
#include <cmath>
#include <glm/common.hpp>
#include <imgui.h>
#include <imgui_internal.h> // For the squares behind a picture

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Rendering/Texture2D.h"
#include "Editor/ImGuiLayer.h"
#include "Editor/Zoom.h"

using namespace tyche;

ImageDocument::ImageDocument(const std::string& file)
	: Document{ file }
	, m_pTexture{ ResourceManager::GetInstance().LoadTexture(file) }
{
}

void ImageDocument::Show()
{
	ShowBar();
	ShowPicture();
}

void ImageDocument::ShowBar()
{
	if (ImGui::Button("Fit"))
		m_IsFitting = true;
	ImGui::SameLine();
	if (ImGui::Button("100%"))
	{
		m_IsFitting = false;
		m_Zoom = 1.f;
	}

	const glm::ivec2 size{ m_pTexture->GetSize() };
	ImGui::SameLine();
	ImGui::AlignTextToFramePadding();
	ImGui::TextDisabled("%d x %d pixels, shown at %.0f%%", size.x, size.y, m_Zoom * 100.f);
}

void ImageDocument::ShowPicture()
{
	const ImGuiIO& io{ ImGui::GetIO() };
	const glm::vec2 corner{ ImGui::GetCursorScreenPos().x, ImGui::GetCursorScreenPos().y };
	const glm::vec2 room{ glm::max(glm::vec2{ ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y }, glm::vec2{ 1.f }) };
	ImGui::InvisibleButton("Picture", { room.x, room.y }, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);

	const glm::vec2 size{ m_pTexture->GetSize() };
	if (ImGui::IsItemActive() && (io.MouseDelta.x != 0.f || io.MouseDelta.y != 0.f))
	{
		m_Middle -= glm::vec2{ io.MouseDelta.x, io.MouseDelta.y } / m_Zoom;
		m_IsFitting = false;
	}
	if (ImGui::IsItemHovered() && io.MouseWheel != 0.f)
	{
		// What is below the mouse stays there
		const glm::vec2 mouse{ glm::vec2{ io.MousePos.x, io.MousePos.y } - corner - room / 2.f };
		const float zoom{ GetNextZoom(m_Zoom, io.MouseWheel) };
		m_Middle += mouse / m_Zoom - mouse / zoom;
		m_Zoom = zoom;
		m_IsFitting = false;
	}
	if (m_IsFitting)
	{
		// Pixel art stays sharp when it is a whole number of times larger
		const glm::vec2 fit{ room / size };
		const float zoom{ std::min(fit.x, fit.y) };
		m_Zoom = std::min(zoom > 1.f ? std::floor(zoom) : zoom, g_LargestZoom);
		m_Middle = size / 2.f;
	}
	m_Middle = glm::clamp(m_Middle, glm::vec2{}, size); // So that it can't get lost

	const glm::vec2 topLeft{ glm::round(corner + room / 2.f - m_Middle * m_Zoom) };
	const glm::vec2 bottomRight{ topLeft + size * m_Zoom };
	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };
	pDrawList->PushClipRect({ corner.x, corner.y }, { corner.x + room.x, corner.y + room.y }, true);

	// Only the squares that are showing, because a large zoom has very many
	const glm::vec2 first{ glm::max(topLeft, corner) };
	const glm::vec2 last{ glm::min(bottomRight, corner + room) };
	if (first.x < last.x && first.y < last.y)
		ImGui::RenderColorRectWithAlphaCheckerboard(pDrawList, { first.x, first.y }, { last.x, last.y }, 0, 1.f, ImGui::GetFontSize() * 0.6f, { topLeft.x - first.x, topLeft.y - first.y });

	ImGuiLayer::ShowPixelArt(m_pTexture->GetSDLTexture(), topLeft, bottomRight - topLeft);
	pDrawList->PopClipRect();
}
