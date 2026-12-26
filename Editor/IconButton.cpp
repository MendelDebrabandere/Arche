#include "Editor/IconButton.h"

#include <initializer_list>
#include <imgui.h>

using namespace tyche;

namespace
{
	// Every icon is on a square from 0 to 1
	class IconPainter final
	{
	public:
		IconPainter(const ImVec2& corner, float size, bool isEnabled)
			: m_Corner{ corner }
			, m_Size{ size }
			, m_Opacity{ isEnabled ? 1.f : 0.35f }
		{
		}

		void Draw(Icon icon) const
		{
			switch (icon)
			{
			case Icon::Save: DrawSave(); break;
			case Icon::Add: DrawAdd(); break;
			case Icon::Select: DrawSelect(); break;
			case Icon::Move: DrawMove(); break;
			case Icon::ShowAll: DrawShowAll(); break;
			case Icon::Play: DrawTriangle({ 0.2f, 0.1f }, { 0.9f, 0.5f }, { 0.2f, 0.9f }, g_Green); break;
			case Icon::Stop: DrawBox({ 0.15f, 0.15f }, { 0.85f, 0.85f }, g_Red); break;
			case Icon::Story: DrawStory(); break;
			case Icon::Folder: DrawFolder(); break;
			case Icon::Scene: DrawScene(); break;
			case Icon::Image: DrawImage(); break;
			case Icon::Sound: DrawSound(); break;
			case Icon::Document: DrawDocument(); break;
			}
		}

	private:
		static constexpr ImVec4 g_White{ 0.8f, 0.8f, 0.8f, 1.f };
		static constexpr ImVec4 g_Yellow{ 0.75f, 0.6f, 0.3f, 1.f };
		static constexpr ImVec4 g_Blue{ 0.35f, 0.6f, 0.85f, 1.f };
		static constexpr ImVec4 g_Dark{ 0.14f, 0.14f, 0.14f, 1.f };
		static constexpr ImVec4 g_Green{ 0.35f, 0.75f, 0.25f, 1.f };
		static constexpr ImVec4 g_Red{ 0.85f, 0.25f, 0.2f, 1.f };

		// A floppy disk
		void DrawSave() const
		{
			DrawBox({ 0.1f, 0.1f }, { 0.9f, 0.9f }, g_White);
			DrawBox({ 0.3f, 0.1f }, { 0.7f, 0.38f }, g_Dark);
			DrawBox({ 0.25f, 0.55f }, { 0.75f, 0.9f }, g_Dark);
		}

		void DrawAdd() const
		{
			DrawBox({ 0.42f, 0.1f }, { 0.58f, 0.9f }, g_Green);
			DrawBox({ 0.1f, 0.42f }, { 0.9f, 0.58f }, g_Green);
		}

		// The arrow of a mouse
		void DrawSelect() const
		{
			DrawTriangle({ 0.25f, 0.05f }, { 0.85f, 0.62f }, { 0.25f, 0.85f }, g_White);
			ImGui::GetWindowDrawList()->AddLine(At({ 0.45f, 0.55f }), At({ 0.62f, 0.95f }), GetColor(g_White), m_Size * 0.13f);
		}

		void DrawMove() const
		{
			DrawBox({ 0.45f, 0.2f }, { 0.55f, 0.8f }, g_White);
			DrawBox({ 0.2f, 0.45f }, { 0.8f, 0.55f }, g_White);
			DrawTriangle({ 0.5f, 0.f }, { 0.68f, 0.22f }, { 0.32f, 0.22f }, g_White);
			DrawTriangle({ 0.5f, 1.f }, { 0.32f, 0.78f }, { 0.68f, 0.78f }, g_White);
			DrawTriangle({ 0.f, 0.5f }, { 0.22f, 0.32f }, { 0.22f, 0.68f }, g_White);
			DrawTriangle({ 1.f, 0.5f }, { 0.78f, 0.68f }, { 0.78f, 0.32f }, g_White);
		}

		// The corners of a frame around something
		void DrawShowAll() const
		{
			for (const float x : { 0.05f, 0.65f })
			{
				DrawBox({ x, 0.05f }, { x + 0.3f, 0.15f }, g_White);
				DrawBox({ x, 0.85f }, { x + 0.3f, 0.95f }, g_White);
			}
			for (const float y : { 0.05f, 0.65f })
			{
				DrawBox({ 0.05f, y }, { 0.15f, y + 0.3f }, g_White);
				DrawBox({ 0.85f, y }, { 0.95f, y + 0.3f }, g_White);
			}
			DrawBox({ 0.35f, 0.35f }, { 0.65f, 0.65f }, g_White);
		}

		// What someone says
		void DrawStory() const
		{
			DrawBox({ 0.05f, 0.12f }, { 0.95f, 0.72f }, g_White);
			DrawTriangle({ 0.2f, 0.7f }, { 0.48f, 0.7f }, { 0.2f, 0.95f }, g_White);
			DrawBox({ 0.2f, 0.27f }, { 0.8f, 0.35f }, g_Dark);
			DrawBox({ 0.2f, 0.47f }, { 0.62f, 0.55f }, g_Dark);
		}

		void DrawFolder() const
		{
			DrawBox({ 0.05f, 0.15f }, { 0.45f, 0.4f }, g_Yellow);
			DrawBox({ 0.05f, 0.25f }, { 0.95f, 0.85f }, g_Yellow);
		}

		// A tree on the ground
		void DrawScene() const
		{
			DrawBox({ 0.05f, 0.78f }, { 0.95f, 0.88f }, g_White);
			DrawBox({ 0.45f, 0.5f }, { 0.55f, 0.8f }, g_Yellow);
			DrawTriangle({ 0.5f, 0.08f }, { 0.78f, 0.62f }, { 0.22f, 0.62f }, g_Green);
		}

		// A landscape in a frame
		void DrawImage() const
		{
			DrawBox({ 0.05f, 0.15f }, { 0.95f, 0.85f }, g_White);
			DrawBox({ 0.12f, 0.22f }, { 0.88f, 0.78f }, g_Dark);
			DrawTriangle({ 0.4f, 0.4f }, { 0.66f, 0.76f }, { 0.14f, 0.76f }, g_White);
			DrawTriangle({ 0.68f, 0.52f }, { 0.86f, 0.76f }, { 0.5f, 0.76f }, g_White);
		}

		// The waves of a recording
		void DrawSound() const
		{
			float x{ 0.1f };
			for (const float height : { 0.2f, 0.55f, 0.85f, 0.4f, 0.65f, 0.25f })
			{
				DrawBox({ x, 0.5f - height / 2.f }, { x + 0.08f, 0.5f + height / 2.f }, g_Blue);
				x += 0.144f;
			}
		}

		// A page with text
		void DrawDocument() const
		{
			DrawBox({ 0.2f, 0.05f }, { 0.8f, 0.95f }, g_White);
			for (const float y : { 0.22f, 0.38f, 0.54f, 0.7f })
				DrawBox({ 0.3f, y }, { 0.7f, y + 0.06f }, g_Dark);
		}

		void DrawBox(const ImVec2& topLeft, const ImVec2& bottomRight, const ImVec4& color) const
		{
			ImGui::GetWindowDrawList()->AddRectFilled(At(topLeft), At(bottomRight), GetColor(color), m_Size * 0.06f);
		}

		void DrawTriangle(const ImVec2& a, const ImVec2& b, const ImVec2& c, const ImVec4& color) const
		{
			ImGui::GetWindowDrawList()->AddTriangleFilled(At(a), At(b), At(c), GetColor(color));
		}

		ImVec2 At(const ImVec2& position) const { return { m_Corner.x + position.x * m_Size, m_Corner.y + position.y * m_Size }; }
		ImU32 GetColor(const ImVec4& color) const { return ImGui::GetColorU32({ color.x, color.y, color.z, m_Opacity }); }

		ImVec2 m_Corner{};
		float m_Size{};
		float m_Opacity{};
	};
}

void tyche::DrawIcon(Icon icon, const glm::vec2& position, float size, bool isEnabled)
{
	IconPainter{ { position.x, position.y }, size, isEnabled }.Draw(icon);
}

bool tyche::ShowIconButton(Icon icon, const char* tooltip, bool isEnabled, bool isActive)
{
	const float size{ ImGui::GetFontSize() * 1.1f };
	const ImVec2 padding{ ImGui::GetFontSize() * 0.5f, ImGui::GetFontSize() * 0.35f };
	const ImVec2 corner{ ImGui::GetCursorScreenPos() };

	ImGui::PushID(static_cast<int>(icon));
	ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(isActive ? ImGuiCol_CheckMark : ImGuiCol_Button));
	ImGui::BeginDisabled(!isEnabled);
	const bool isClicked{ ImGui::Button("##Icon", { size + padding.x * 2.f, size + padding.y * 2.f }) };
	ImGui::EndDisabled();
	ImGui::PopStyleColor();
	ImGui::PopID();
	ImGui::SetItemTooltip("%s", tooltip);

	DrawIcon(icon, { corner.x + padding.x, corner.y + padding.y }, size, isEnabled);
	return isClicked;
}
