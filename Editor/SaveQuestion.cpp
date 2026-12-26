#include "Editor/SaveQuestion.h"

#include <imgui.h>

using namespace tyche;

SaveAnswer tyche::ShowSaveQuestion(const char* title, const std::string& text)
{
	const ImVec2 middle{ ImGui::GetMainViewport()->GetCenter() };
	ImGui::SetNextWindowPos(middle, ImGuiCond_Appearing, { 0.5f, 0.5f });
	if (!ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return SaveAnswer::None;

	SaveAnswer answer{};
	ImGui::TextUnformatted(text.c_str());
	if (ImGui::Button("Save"))
		answer = SaveAnswer::Save;
	ImGui::SameLine();
	if (ImGui::Button("Don't Save"))
		answer = SaveAnswer::DontSave;
	ImGui::SameLine();
	if (ImGui::Button("Cancel"))
		answer = SaveAnswer::Cancel;

	if (answer != SaveAnswer::None)
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	return answer;
}
