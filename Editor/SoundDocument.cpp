#include "Editor/SoundDocument.h"

#include <imgui.h>

#include "Editor/IconButton.h"

using namespace tyche;

void SoundDocument::Show()
{
	constexpr int volume{ 100 };
	constexpr float fadeTime{ 0.05f }; // Just enough to not hear a click

	if (ShowIconButton(Icon::Play, "Play", !m_IsPlaying))
	{
		m_Sound.PlayLoop(SoundGroup::Music, GetFile(), volume, 0.f);
		m_IsPlaying = true;
	}
	ImGui::SameLine();
	if (ShowIconButton(Icon::Stop, "Stop", m_IsPlaying))
	{
		m_Sound.StopLoop(SoundGroup::Music, fadeTime);
		m_IsPlaying = false;
	}
	ImGui::SameLine();
	ImGui::AlignTextToFramePadding();
	ImGui::TextDisabled("%s", m_IsPlaying ? "Playing, and starting again at the end" : GetFile().c_str());
}
