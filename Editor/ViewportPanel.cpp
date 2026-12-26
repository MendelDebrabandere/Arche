#include "Editor/ViewportPanel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <ranges>
#include <string>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <imgui.h>

#include "Tyche/Rendering/Renderer.h"
#include "Tyche/Scene/PropertyList.h"
#include "Tyche/Scene/Scene.h"
#include "Tyche/Scene/SceneManager.h"
#include "Editor/ContentBrowserPanel.h"
#include "Editor/ImGuiLayer.h"
#include "Editor/Labels.h"
#include "Editor/Picking.h"
#include "Editor/SceneEditor.h"

using namespace tyche;

namespace
{
	// The smallest one still fits in the largest texture of a graphics card
	constexpr std::array g_Zooms{ 0.25f, 0.5f, 0.75f, 1.f, 1.5f, 2.f, 3.f, 4.f, 6.f, 8.f };

	constexpr ImU32 g_SelectionColor{ IM_COL32(255, 170, 30, 255) };
	constexpr ImU32 g_MarkerColor{ IM_COL32(255, 255, 255, 255) };
	constexpr ImU32 g_OutlineColor{ IM_COL32(20, 20, 20, 255) };
	constexpr ImU32 g_XColor{ IM_COL32(230, 60, 50, 255) };
	constexpr ImU32 g_YColor{ IM_COL32(120, 200, 40, 255) };

	// In the size of the text, so that it fits every screen
	float GetArrowLength() { return ImGui::GetFontSize() * 4.f; }
	float GetMarkerSize() { return ImGui::GetFontSize() * 0.5f; }

	ImVec2 ToImGui(const glm::vec2& value) { return { value.x, value.y }; }
	glm::vec2 FromImGui(const ImVec2& value) { return { value.x, value.y }; }

	void DrawArrow(const glm::vec2& start, const glm::vec2& direction, ImU32 color)
	{
		const float size{ ImGui::GetFontSize() * 0.4f };
		const glm::vec2 end{ start + direction * GetArrowLength() };
		const glm::vec2 side{ direction.y, direction.x };
		ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };
		pDrawList->AddLine(ToImGui(start), ToImGui(end), color, size * 0.4f);
		pDrawList->AddTriangleFilled(ToImGui(end + direction * size * 2.f), ToImGui(end + side * size), ToImGui(end - side * size), color);
	}

	bool IsOnArrow(const glm::vec2& mouse, const glm::vec2& start, const glm::vec2& direction)
	{
		const glm::vec2 distance{ mouse - start };
		const float along{ distance.x * direction.x + distance.y * direction.y };
		const float beside{ std::abs(distance.x * direction.y + distance.y * direction.x) };
		return along > 0.f && along < GetArrowLength() + ImGui::GetFontSize() && beside < ImGui::GetFontSize() * 0.4f;
	}
}

ViewportPanel::ViewportPanel(const glm::ivec2& resolution)
	: m_GameResolution{ resolution }
{
}

void ViewportPanel::Show(SceneEditor& editor)
{
	const bool isVisible{ ImGui::Begin(Name, nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse) };
	m_IsFocused = ImGui::IsWindowFocused();
	if (m_File != editor.GetFile())
	{
		m_File = editor.GetFile();
		ShowAll();
	}
	if (isVisible)
	{
		const glm::vec2 corner{ ShowPicture() };
		if (!editor.IsLocked())
		{
			MoveCamera(corner);
			HandleMouse(editor, corner);
			HandleDrop(editor, corner);
			HandleKeys(editor);
			ShowMarkers(corner);
			ShowSelection(editor, corner);
		}
	}
	ImGui::End();
}

void ViewportPanel::ShowAll()
{
	m_IsShowingAll = true;
	m_AllArea.reset();
}

void ViewportPanel::PrepareView(bool isPlaying)
{
	if (isPlaying)
		PrepareGameView();
	else
		PrepareEditView();
}

void ViewportPanel::PrepareGameView()
{
	// Only whole times larger, just like in a window
	const glm::vec2 fit{ m_Room / glm::vec2{ m_GameResolution } };
	const int scale{ std::max(1, static_cast<int>(std::min(fit.x, fit.y))) };
	m_Resolution = m_GameResolution;
	m_Scale = static_cast<float>(scale);
	Renderer::GetInstance().SetScreen(m_Resolution, scale);
}

void ViewportPanel::PrepareEditView()
{
	Scene* pScene{ SceneManager::GetInstance().GetActiveScene() };
	if (!pScene) return;

	if (m_IsShowingAll)
	{
		if (!m_AllArea)
			m_AllArea = GetWorldArea(*pScene).value_or(FloatRect{ 0.f, 0.f, static_cast<float>(m_GameResolution.x), static_cast<float>(m_GameResolution.y) });
		FitCamera(*m_AllArea);
	}

	m_Scale = m_Zoom;
	m_Resolution = glm::max(glm::ivec2{ glm::ceil(m_Room / m_Zoom) }, glm::ivec2{ 1 });
	Renderer::GetInstance().SetScreen(m_Resolution, static_cast<int>(std::ceil(m_Zoom)));
	pScene->SetParallax(false);
	pScene->GetCamera().SetPosition(glm::round(m_CameraPosition));
}

void ViewportPanel::FitCamera(const FloatRect& area)
{
	constexpr float margin{ 1.05f };
	const glm::vec2 size{ area.w, area.h };
	const glm::vec2 fit{ m_Room / glm::max(size * margin, glm::vec2{ 1.f }) };
	m_Zoom = std::clamp(std::min(fit.x, fit.y), g_Zooms.front(), g_Zooms.back());
	m_CameraPosition = glm::vec2{ area.x, area.y } + (size - m_Room / m_Zoom) / 2.f;
}

// Returns where the picture starts
glm::vec2 ViewportPanel::ShowPicture()
{
	m_Room = glm::max(glm::floor(FromImGui(ImGui::GetContentRegionAvail())), glm::vec2{ 1.f });
	const glm::vec2 size{ glm::vec2{ m_Resolution } * m_Scale };
	const glm::vec2 corner{ FromImGui(ImGui::GetCursorScreenPos()) + glm::max(glm::floor((m_Room - size) / 2.f), glm::vec2{}) };
	ImGuiLayer::ShowPixelArt(Renderer::GetInstance().GetScreen(), corner, size);

	// A picture doesn't react to the mouse, but a button on top of it does
	ImGui::SetCursorScreenPos(ToImGui(corner));
	ImGui::InvisibleButton("Picture", ToImGui(glm::min(size, m_Room)), ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
	return corner;
}

void ViewportPanel::MoveCamera(const glm::vec2& corner)
{
	const ImGuiIO& io{ ImGui::GetIO() };
	if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Right, 0.f))
	{
		m_CameraPosition -= FromImGui(io.MouseDelta) / m_Zoom;
		m_IsShowingAll = false;
	}

	if (!ImGui::IsItemHovered() || io.MouseWheel == 0.f) return;

	const auto next{ std::ranges::upper_bound(g_Zooms, m_Zoom) };
	const auto same{ std::ranges::lower_bound(g_Zooms, m_Zoom) };
	const float zoom{ io.MouseWheel > 0.f ? (next == g_Zooms.end() ? g_Zooms.back() : *next) : (same == g_Zooms.begin() ? g_Zooms.front() : *std::prev(same)) };

	// What is below the mouse stays there
	const glm::vec2 mouse{ FromImGui(ImGui::GetMousePos()) - corner };
	m_CameraPosition += mouse / m_Zoom - mouse / zoom;
	m_Zoom = zoom;
	m_IsShowingAll = false;
}

void ViewportPanel::HandleMouse(SceneEditor& editor, const glm::vec2& corner)
{
	const glm::vec2 mouse{ GetMouse(corner) };
	const Scene* pScene{ SceneManager::GetInstance().GetActiveScene() };

	if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && pScene)
	{
		const GameObject* pSelected{ GetSelected(editor) };
		glm::vec2 axes{};
		if (CanMove(editor))
		{
			const glm::vec2 start{ WorldToScreen(*pSelected, pSelected->GetTransform()->GetWorldPosition()) * m_Scale };
			if (IsOnArrow(mouse * m_Scale, start, { 1.f, 0.f }))
				axes = { 1.f, 0.f };
			else if (IsOnArrow(mouse * m_Scale, start, { 0.f, 1.f }))
				axes = { 0.f, 1.f };
			else if (FindObject(*pScene, mouse) == pSelected)
				axes = { 1.f, 1.f };
		}

		// The first click only selects. Otherwise the ground would move whenever someone clicks next to a flower.
		if (axes == glm::vec2{})
			editor.Select(FindObject(*pScene, mouse));
		else
			m_Drag = { axes, mouse, pSelected->GetTransform()->GetLocalPosition() };
	}

	if (!ImGui::IsMouseDown(ImGuiMouseButton_Left) || !CanMove(editor))
		m_Drag.reset();
	if (m_Drag && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
		DragObject(editor, mouse);
}

// Something that can't be seen in the game still needs a spot to click on
void ViewportPanel::ShowMarkers(const glm::vec2& corner) const
{
	const Scene* pScene{ SceneManager::GetInstance().GetActiveScene() };
	if (!pScene) return;

	const float size{ GetMarkerSize() };
	const glm::vec2 end{ corner + glm::vec2{ m_Resolution } * m_Scale };
	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };
	pDrawList->PushClipRect(ToImGui(corner), ToImGui(end), true);
	for (const GameObject* pMarker : GetMarkers(*pScene))
	{
		const glm::vec2 position{ corner + WorldToScreen(*pMarker, pMarker->GetTransform()->GetWorldPosition()) * m_Scale };
		pDrawList->AddNgonFilled(ToImGui(position), size, g_OutlineColor, 4);
		pDrawList->AddNgonFilled(ToImGui(position), size * 0.6f, g_MarkerColor, 4);

		const std::string label{ GetLabel(*pMarker) };
		const glm::vec2 textSize{ FromImGui(ImGui::CalcTextSize(label.c_str())) };
		const glm::vec2 text{ glm::round(position - glm::vec2{ textSize.x / 2.f, size + textSize.y }) };
		pDrawList->AddText(ToImGui(text + 1.f), g_OutlineColor, label.c_str());
		pDrawList->AddText(ToImGui(text), g_MarkerColor, label.c_str());
	}
	pDrawList->PopClipRect();
}

// The markers are drawn on top of everything, so they come first
GameObject* ViewportPanel::FindObject(const Scene& scene, const glm::vec2& mouse) const
{
	for (GameObject* pMarker : GetMarkers(scene) | std::views::reverse)
	{
		const glm::vec2 position{ WorldToScreen(*pMarker, pMarker->GetTransform()->GetWorldPosition()) };
		if (glm::distance(position, mouse) * m_Scale <= GetMarkerSize())
			return pMarker;
	}
	return FindObjectAt(scene, mouse);
}

void ViewportPanel::DragObject(SceneEditor& editor, const glm::vec2& mouse) const
{
	// In whole pixels, because pixel art has nothing in between
	const glm::vec2 position{ m_Drag->StartPosition + glm::round(mouse - m_Drag->StartMouse) * m_Drag->Axes };
	editor.Change(*editor.GetSelected(), "", "position", ToText(position));
}

// An image from the content browser becomes an object
void ViewportPanel::HandleDrop(SceneEditor& editor, const glm::vec2& corner) const
{
	if (!ImGui::BeginDragDropTarget()) return;

	if (const ImGuiPayload* pPayload{ ImGui::AcceptDragDropPayload(ContentBrowserPanel::ImagePayload) })
		editor.AddImage(static_cast<const char*>(pPayload->Data), glm::round(m_CameraPosition) + GetMouse(corner));
	ImGui::EndDragDropTarget();
}

void ViewportPanel::HandleKeys(const SceneEditor& editor)
{
	const ImGuiIO& io{ ImGui::GetIO() };
	if (!m_IsFocused || io.WantTextInput || io.KeyCtrl || io.KeyAlt) return;

	if (ImGui::IsKeyPressed(ImGuiKey_Q, false))
		m_Tool = Tool::Select;
	if (ImGui::IsKeyPressed(ImGuiKey_W, false))
		m_Tool = Tool::Move;
	if (const GameObject* pSelected{ GetSelected(editor) }; pSelected && ImGui::IsKeyPressed(ImGuiKey_F, false))
		FocusOn(*pSelected);
	if (ImGui::IsKeyPressed(ImGuiKey_Home, false))
		ShowAll();
}

void ViewportPanel::ShowSelection(const SceneEditor& editor, const glm::vec2& corner) const
{
	const GameObject* pSelected{ GetSelected(editor) };
	if (!pSelected) return;

	const glm::vec2 end{ corner + glm::vec2{ m_Resolution } * m_Scale };
	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };
	pDrawList->PushClipRect(ToImGui(corner), ToImGui(end), true);
	if (const auto area{ GetScreenArea(*pSelected) })
	{
		const glm::vec2 topLeft{ corner + glm::vec2{ area->x, area->y } * m_Scale };
		const glm::vec2 bottomRight{ topLeft + glm::vec2{ area->w, area->h } * m_Scale };
		pDrawList->AddRect(ToImGui(topLeft), ToImGui(bottomRight), g_SelectionColor, 0.f, 2.f);
	}

	const glm::vec2 position{ corner + WorldToScreen(*pSelected, pSelected->GetTransform()->GetWorldPosition()) * m_Scale };
	if (CanMove(editor))
	{
		DrawArrow(position, { 1.f, 0.f }, g_XColor);
		DrawArrow(position, { 0.f, 1.f }, g_YColor);
	}
	pDrawList->AddCircleFilled(ToImGui(position), ImGui::GetFontSize() * 0.25f, g_SelectionColor);
	pDrawList->PopClipRect();
}

void ViewportPanel::FocusOn(const GameObject& object)
{
	const auto area{ GetScreenArea(object) };
	const glm::vec2 middle{ area ? glm::vec2{ area->x + area->w / 2.f, area->y + area->h / 2.f }
		: WorldToScreen(object, object.GetTransform()->GetWorldPosition()) };
	m_CameraPosition += middle - glm::vec2{ m_Resolution } / 2.f;
	m_IsShowingAll = false;
}

// Another place can be on the screen than the one that it is in
GameObject* ViewportPanel::GetSelected(const SceneEditor& editor) const
{
	GameObject* pSelected{ editor.GetSelected() };
	return pSelected && pSelected->GetScene() == SceneManager::GetInstance().GetActiveScene() ? pSelected : nullptr;
}

bool ViewportPanel::CanMove(const SceneEditor& editor) const
{
	const GameObject* pSelected{ GetSelected(editor) };
	return m_Tool == Tool::Move && pSelected && editor.CanEdit(*pSelected);
}

// In the pixels of the game
glm::vec2 ViewportPanel::GetMouse(const glm::vec2& corner) const
{
	return (FromImGui(ImGui::GetMousePos()) - corner) / m_Scale;
}
