#include "Editor/ViewportPanel.h"

#include <algorithm>
#include <cmath>
#include <glm/common.hpp>
#include <imgui.h>

#include "Arche/Rendering/Renderer.h"
#include "Arche/Scene/PropertyList.h"
#include "Arche/Scene/Scene.h"
#include "Arche/Scene/SceneManager.h"
#include "Editor/ImGuiLayer.h"
#include "Editor/Picking.h"
#include "Editor/SceneEditor.h"

using namespace arche;

namespace
{
	constexpr ImU32 g_SelectionColor{ IM_COL32(255, 170, 30, 255) };
	constexpr ImU32 g_XColor{ IM_COL32(230, 60, 50, 255) };
	constexpr ImU32 g_YColor{ IM_COL32(120, 200, 40, 255) };

	// In the size of the text, so that it fits every screen
	float GetArrowLength() { return ImGui::GetFontSize() * 4.f; }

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
	: m_Resolution{ resolution }
{
}

void ViewportPanel::Show(SceneEditor& editor)
{
	const bool isVisible{ ImGui::Begin(Name) };
	m_IsFocused = ImGui::IsWindowFocused();
	if (isVisible)
	{
		const glm::vec2 corner{ ShowPicture() };
		if (!editor.IsLocked())
		{
			HandleMouse(editor, corner);
			HandleKeys(editor);
			ShowSelection(editor, corner);
		}
	}
	ImGui::End();
}

void ViewportPanel::MoveCamera() const
{
	Scene* pScene{ SceneManager::GetInstance().GetActiveScene() };
	if (pScene && m_CameraPosition)
		pScene->GetCamera().SetPosition(glm::round(*m_CameraPosition));
}

// Returns where the picture starts
glm::vec2 ViewportPanel::ShowPicture()
{
	// Only whole times larger, just like in a window, and in the middle
	const glm::vec2 room{ FromImGui(ImGui::GetContentRegionAvail()) };
	const glm::vec2 resolution{ m_Resolution };
	m_Scale = std::max(1, static_cast<int>(std::min(room.x / resolution.x, room.y / resolution.y)));
	const glm::vec2 size{ m_Resolution * m_Scale };
	const glm::vec2 corner{ FromImGui(ImGui::GetCursorScreenPos()) + glm::max(glm::floor((room - size) / 2.f), glm::vec2{}) };

	ImGui::SetCursorScreenPos(ToImGui(corner));
	ImGuiLayer::ShowPixelArt(Renderer::GetInstance().GetScreen(), size);

	// A picture doesn't react to the mouse, but a button on top of it does
	ImGui::SetCursorScreenPos(ToImGui(corner));
	ImGui::InvisibleButton("Picture", ToImGui(size), ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
	return corner;
}

void ViewportPanel::HandleMouse(SceneEditor& editor, const glm::vec2& corner)
{
	const glm::vec2 mouse{ GetMouse(corner) };
	const Scene* pScene{ SceneManager::GetInstance().GetActiveScene() };

	if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Right, 0.f) && pScene)
		m_CameraPosition = m_CameraPosition.value_or(pScene->GetCamera().GetPosition()) - FromImGui(ImGui::GetIO().MouseDelta) / static_cast<float>(m_Scale);

	if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && pScene)
	{
		const GameObject* pSelected{ GetSelected(editor) };
		glm::vec2 axes{};
		if (CanMove(editor))
		{
			const glm::vec2 start{ WorldToScreen(*pSelected, pSelected->GetTransform()->GetWorldPosition()) * static_cast<float>(m_Scale) };
			if (IsOnArrow(mouse * static_cast<float>(m_Scale), start, { 1.f, 0.f }))
				axes = { 1.f, 0.f };
			else if (IsOnArrow(mouse * static_cast<float>(m_Scale), start, { 0.f, 1.f }))
				axes = { 0.f, 1.f };
			else if (FindObjectAt(*pScene, mouse) == pSelected)
				axes = { 1.f, 1.f };
		}

		// The first click only selects. Otherwise the ground would move whenever someone clicks next to a flower.
		if (axes == glm::vec2{})
			editor.Select(FindObjectAt(*pScene, mouse));
		else
			m_Drag = { axes, mouse, pSelected->GetTransform()->GetLocalPosition() };
	}

	if (!ImGui::IsMouseDown(ImGuiMouseButton_Left) || !CanMove(editor))
		m_Drag.reset();
	if (m_Drag && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
		DragObject(editor, mouse);
}

void ViewportPanel::DragObject(SceneEditor& editor, const glm::vec2& mouse) const
{
	// In whole pixels, because pixel art has nothing in between
	const glm::vec2 position{ m_Drag->StartPosition + glm::round(mouse - m_Drag->StartMouse) * m_Drag->Axes };
	editor.Change(*editor.GetSelected(), "", "position", ToText(position));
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
}

void ViewportPanel::ShowSelection(const SceneEditor& editor, const glm::vec2& corner) const
{
	const GameObject* pSelected{ GetSelected(editor) };
	if (!pSelected) return;

	const float scale{ static_cast<float>(m_Scale) };
	const glm::vec2 end{ corner + glm::vec2{ m_Resolution } * scale };
	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };
	pDrawList->PushClipRect(ToImGui(corner), ToImGui(end), true);
	if (const auto area{ GetScreenArea(*pSelected) })
	{
		const glm::vec2 topLeft{ corner + glm::vec2{ area->x, area->y } * scale };
		const glm::vec2 bottomRight{ topLeft + glm::vec2{ area->w, area->h } * scale };
		pDrawList->AddRect(ToImGui(topLeft), ToImGui(bottomRight), g_SelectionColor, 0.f, 2.f);
	}

	const glm::vec2 position{ corner + WorldToScreen(*pSelected, pSelected->GetTransform()->GetWorldPosition()) * scale };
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
	const Camera& camera{ object.GetScene()->GetCamera() };
	const auto area{ GetScreenArea(object) };
	const glm::vec2 middle{ area ? glm::vec2{ area->x + area->w / 2.f, area->y + area->h / 2.f }
		: WorldToScreen(object, object.GetTransform()->GetWorldPosition()) };

	const GameObject* pRoot{ &object };
	while (pRoot->GetParent())
		pRoot = pRoot->GetParent();
	if (pRoot->GetScrollFactor() != 0.f) // Otherwise the camera doesn't change where it is
		m_CameraPosition = camera.GetPosition() + (middle - glm::vec2{ m_Resolution } / 2.f) / pRoot->GetScrollFactor();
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
	return (FromImGui(ImGui::GetMousePos()) - corner) / static_cast<float>(m_Scale);
}
