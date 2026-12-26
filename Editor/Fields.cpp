#include "Editor/Fields.h"

#include <cmath>
#include <imgui.h>

#include "Editor/ImGuiLayer.h"

using namespace tyche;

namespace
{
	int ResizeText(ImGuiInputTextCallbackData* pData)
	{
		if (pData->EventFlag == ImGuiInputTextFlags_CallbackResize)
		{
			auto& text{ *static_cast<std::string*>(pData->UserData) };
			text.resize(static_cast<size_t>(pData->BufTextLen));
			pData->Buf = text.data();
		}
		return 0;
	}

	struct TextArea
	{
		std::string& Text;
		int& Cursor;
	};

	int UpdateTextArea(ImGuiInputTextCallbackData* pData)
	{
		auto& area{ *static_cast<TextArea*>(pData->UserData) };
		if (pData->EventFlag == ImGuiInputTextFlags_CallbackAlways)
			area.Cursor = pData->CursorPos;
		else
		{
			pData->UserData = &area.Text;
			ResizeText(pData);
		}
		return 0;
	}

	template <typename T>
	T Read(const std::string& text)
	{
		T value{};
		FromText(text, value);
		return value;
	}

	// Dragging goes in steps that fit most values, and a double click makes it possible to type any number
	constexpr const char* g_NumberFormat{ "%.6g" };
	constexpr const char* g_Label{ "##Value" };

	float GetDragSpeed(float value)
	{
		return std::abs(value) < 5.f ? 0.01f : 0.25f;
	}

	bool ShowValue(bool& value) { return ImGui::Checkbox(g_Label, &value); }
	bool ShowValue(int& value) { return ImGui::DragInt(g_Label, &value, 0.1f); }
	bool ShowValue(std::uint32_t& value) { return ImGui::DragScalar(g_Label, ImGuiDataType_U32, &value, 0.1f); }
	bool ShowValue(float& value) { return ImGui::DragFloat(g_Label, &value, GetDragSpeed(value), 0.f, 0.f, g_NumberFormat); }
	bool ShowValue(glm::vec2& value) { return ImGui::DragFloat2(g_Label, &value.x, 0.25f, 0.f, 0.f, g_NumberFormat, ImGuiSliderFlags_ColorMarkers); }
	bool ShowValue(Rect& value) { return ImGui::DragInt4(g_Label, &value.x, 0.25f); }
	bool ShowValue(FloatRect& value) { return ImGui::DragFloat4(g_Label, &value.x, 0.25f, 0.f, 0.f, g_NumberFormat); }

	bool ShowValue(Color& value)
	{
		constexpr float most{ 255.f };
		float parts[4]{ value.r / most, value.g / most, value.b / most, value.a / most };
		if (!ImGui::ColorEdit4(g_Label, parts, ImGuiColorEditFlags_AlphaPreviewHalf)) return false;

		const auto toByte = [&parts](int index) { return static_cast<std::uint8_t>(std::lround(parts[index] * most)); };
		value = { toByte(0), toByte(1), toByte(2), toByte(3) };
		return true;
	}

	// Returns true when this is the type of the property
	template <typename T>
	bool TryShow(const PropertyList::Property& property, std::optional<std::string>& result)
	{
		if (property.Type != typeid(T)) return false;

		T value{ Read<T>(property.Text) };
		if (ShowValue(value))
			result = ToText(value);
		return true;
	}

	std::optional<std::string> ShowChoices(const PropertyList::Property& property)
	{
		std::optional<std::string> result{};
		if (ImGui::BeginCombo(g_Label, property.Text.c_str()))
		{
			for (const std::string& choice : property.Choices)
			{
				if (ImGui::Selectable(choice.c_str(), choice == property.Text))
					result = choice;
			}
			ImGui::EndCombo();
		}
		return result;
	}
}

bool tyche::ShowTextField(const char* label, const char* hint, std::string& text)
{
	ImGui::InputTextWithHint(label, hint, text.data(), text.capacity() + 1, ImGuiInputTextFlags_CallbackResize, ResizeText, &text);
	return ImGui::IsItemDeactivatedAfterEdit();
}

void tyche::ShowTextArea(const char* label, std::string& text, int& cursor, const glm::vec2& size, bool isWrapping)
{
	ImGuiInputTextFlags flags{ ImGuiInputTextFlags_AllowTabInput | ImGuiInputTextFlags_CallbackResize | ImGuiInputTextFlags_CallbackAlways };
	if (isWrapping)
		flags |= ImGuiInputTextFlags_WordWrap;

	TextArea area{ text, cursor };
	ImGui::PushFont(ImGuiLayer::GetCodeFont(), 0.f);
	ImGui::InputTextMultiline(label, text.data(), text.capacity() + 1, { size.x, size.y }, flags, UpdateTextArea, &area);
	ImGui::PopFont();
}

std::optional<std::string> tyche::ShowField(const PropertyList::Property& property)
{
	ImGui::SetNextItemWidth(-1.f);
	if (!property.Choices.empty())
		return ShowChoices(property);

	std::optional<std::string> result{};
	if (TryShow<bool>(property, result) || TryShow<int>(property, result) || TryShow<std::uint32_t>(property, result)
		|| TryShow<float>(property, result) || TryShow<glm::vec2>(property, result) || TryShow<Rect>(property, result) || TryShow<FloatRect>(property, result)
		|| TryShow<Color>(property, result))
		return result;

	std::string text{ property.Text };
	if (ShowTextField(g_Label, "", text))
		result = text;
	return result;
}
