#include "Editor/OutlinerPanel.h"

#include <algorithm>
#include <imgui.h>

#include "Tyche/Scene/Scene.h"
#include "Tyche/Scene/SceneManager.h"
#include "Editor/Fields.h"
#include "Editor/Labels.h"
#include "Editor/SceneEditor.h"

using namespace tyche;

namespace
{
	std::string ToLower(std::string text)
	{
		std::ranges::transform(text, text.begin(), [](unsigned char letter) { return static_cast<char>(std::tolower(letter)); });
		return text;
	}
}

void OutlinerPanel::Show(SceneEditor& editor)
{
	const Scene* pScene{ SceneManager::GetInstance().GetActiveScene() };
	if (ImGui::Begin(Name) && pScene)
	{
		ImGui::SetNextItemWidth(-1.f);
		ShowTextField("##Search", "Search...", m_Search);

		constexpr ImGuiTableFlags flags{ ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV };
		if (ImGui::BeginTable("Objects", 2, flags))
		{
			ImGui::TableSetupScrollFreeze(0, 1);
			ImGui::TableSetupColumn("Item Label", ImGuiTableColumnFlags_WidthStretch, 2.f);
			ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 1.f);
			ImGui::TableHeadersRow();

			for (const auto& pObject : pScene->GetAllObjects())
				ShowObject(editor, *pObject);
			ImGui::EndTable();
		}
		m_pLastSelected = editor.GetSelected();
	}
	ImGui::End();
}

void OutlinerPanel::ShowObject(SceneEditor& editor, GameObject& object)
{
	if (!object.IsSaved() || object.IsMarkedAsDead() || !IsFound(object)) return;

	const bool hasChildren{ std::ranges::any_of(object.GetChildren(), [this](const auto& pChild) { return pChild->IsSaved() && IsFound(*pChild); }) };
	const bool isSelected{ editor.GetSelected() == &object };

	ImGui::TableNextRow();
	ImGui::TableNextColumn();
	ImGuiTreeNodeFlags flags{ ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_DefaultOpen };
	if (!hasChildren)
		flags |= ImGuiTreeNodeFlags_Leaf;
	if (isSelected)
		flags |= ImGuiTreeNodeFlags_Selected;

	// Gray is for what was made in code, because that can't change here
	ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetColorU32(object.GetSource() ? ImGuiCol_Text : ImGuiCol_TextDisabled));
	const bool isOpen{ ImGui::TreeNodeEx(&object, flags, "%s", GetLabel(object).c_str()) };
	if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
		editor.Select(&object);
	else if (isSelected && m_pLastSelected != &object && !ImGui::IsItemVisible())
		ImGui::SetScrollHereY();

	ImGui::TableNextColumn();
	const bool isMarker{ object.GetComponents().size() == 1 }; // Everything has a Transform
	ImGui::TextUnformatted(isMarker ? "Marker" : GetLabel(*object.GetComponents().back()).c_str()); // The last one says the most about it
	ImGui::PopStyleColor();

	if (!isOpen) return;
	for (const auto& pChild : object.GetChildren())
		ShowObject(editor, *pChild);
	ImGui::TreePop();
}

bool OutlinerPanel::IsFound(const GameObject& object) const
{
	return ToLower(GetLabel(object)).find(ToLower(m_Search)) != std::string::npos
		|| std::ranges::any_of(object.GetChildren(), [this](const auto& pChild) { return IsFound(*pChild); });
}
