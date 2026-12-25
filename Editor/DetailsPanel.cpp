#include "Editor/DetailsPanel.h"

#include <algorithm>
#include <imgui.h>

#include "Tyche/Scene/ComponentRegistry.h"
#include "Tyche/Scene/PropertyList.h"
#include "Editor/Fields.h"
#include "Editor/Labels.h"
#include "Editor/SceneEditor.h"

using namespace tyche;

void DetailsPanel::Show(SceneEditor& editor)
{
	if (ImGui::Begin(Name))
	{
		if (GameObject* pObject{ editor.GetSelected() })
			ShowObject(editor, *pObject);
		else
			ImGui::TextDisabled("Select an object to view details.");
	}
	ImGui::End();
}

void DetailsPanel::ShowObject(SceneEditor& editor, GameObject& object)
{
	ImGui::PushID(&object); // So that a field never goes on with the value of another object
	ImGui::BeginDisabled(!editor.CanEdit(object));
	ImGui::SetNextItemWidth(-1.f);
	std::string name{ object.GetName() };
	if (ShowTextField("##Name", "Unnamed", name))
		editor.Change(object, "", PropertyPath::Name, name);
	ImGui::EndDisabled();

	PropertyList properties{};
	object.DescribeProperties(properties);
	ShowCategory(editor, object, "Object", "", properties);

	for (const auto& pComponent : object.GetComponents())
	{
		PropertyList componentProperties{};
		pComponent->DescribeProperties(componentProperties);
		if (!componentProperties.GetAll().empty())
			ShowCategory(editor, object, GetLabel(*pComponent), ComponentRegistry::GetInstance().FindName(*pComponent), componentProperties);
	}
	ImGui::PopID();
}

void DetailsPanel::ShowCategory(SceneEditor& editor, const GameObject& object, const std::string& label, const std::string& component, const PropertyList& properties)
{
	ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetColorU32(ImGuiCol_TableHeaderBg));
	const bool isOpen{ ImGui::CollapsingHeader(label.c_str(), ImGuiTreeNodeFlags_DefaultOpen) };
	ImGui::PopStyleColor();
	if (!isOpen) return;

	const bool canEdit{ editor.CanEdit(object, component) && (label == "Object" || !component.empty()) };
	ImGui::BeginDisabled(!canEdit);
	constexpr ImGuiTableFlags flags{ ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInner | ImGuiTableFlags_NoSavedSettings };
	if (ImGui::BeginTable(label.c_str(), 2, flags))
	{
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 2.f);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 3.f);
		for (const PropertyList::Property& property : properties.GetAll())
		{
			ImGui::PushID(property.Name.c_str());
			ImGui::TableNextColumn();
			ImGui::AlignTextToFramePadding();
			ImGui::TextUnformatted(GetLabel(property.Name).c_str());
			ImGui::TableNextColumn();
			if (const auto value{ ShowField(property) })
				editor.Change(object, component, property.Name, *value);
			ImGui::PopID();
		}
		ImGui::EndTable();
	}
	ImGui::EndDisabled();
}
