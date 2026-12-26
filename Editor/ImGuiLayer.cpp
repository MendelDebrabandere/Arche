#include "Editor/ImGuiLayer.h"

#include <stdexcept>
#include <SDL3/SDL.h>
#include <glm/common.hpp>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>

#include "Tyche/Core/Platform.h"
#include "Tyche/Rendering/Renderer.h"

using namespace tyche;

namespace
{
	constexpr ImVec4 GetGray(float brightness, float opacity = 1.f)
	{
		return { brightness, brightness, brightness, opacity };
	}

	// Dark and flat, like the editor of Unreal, for those who are used to that
	void SetColors(ImGuiStyle& style)
	{
		constexpr ImVec4 blue{ 0.f, 0.44f, 0.88f, 1.f };
		constexpr ImVec4 darkBlue{ 0.f, 0.27f, 0.54f, 1.f };
		constexpr ImVec4 background{ GetGray(0.08f) };
		constexpr ImVec4 panel{ GetGray(0.14f) };
		constexpr ImVec4 field{ GetGray(0.06f) };
		constexpr ImVec4 header{ GetGray(0.185f) };
		constexpr ImVec4 hovered{ GetGray(0.34f) };

		ImGui::StyleColorsDark();
		auto& colors{ style.Colors };
		colors[ImGuiCol_Text] = GetGray(0.78f);
		colors[ImGuiCol_TextDisabled] = GetGray(0.45f);
		colors[ImGuiCol_WindowBg] = panel;
		colors[ImGuiCol_PopupBg] = GetGray(0.11f);
		colors[ImGuiCol_MenuBarBg] = background;
		colors[ImGuiCol_DockingEmptyBg] = background;
		colors[ImGuiCol_Border] = background;
		colors[ImGuiCol_Separator] = background;
		colors[ImGuiCol_SeparatorHovered] = blue;
		colors[ImGuiCol_SeparatorActive] = blue;
		colors[ImGuiCol_ResizeGripHovered] = blue;
		colors[ImGuiCol_ResizeGripActive] = blue;
		colors[ImGuiCol_DockingPreview] = { blue.x, blue.y, blue.z, 0.5f };

		for (const ImGuiCol title : { ImGuiCol_TitleBg, ImGuiCol_TitleBgActive, ImGuiCol_TitleBgCollapsed, ImGuiCol_Tab, ImGuiCol_TabDimmed })
			colors[title] = background;
		for (const ImGuiCol tab : { ImGuiCol_TabSelected, ImGuiCol_TabDimmedSelected, ImGuiCol_TabHovered })
			colors[tab] = panel;
		colors[ImGuiCol_TabSelectedOverline] = blue;
		colors[ImGuiCol_TabDimmedSelectedOverline] = panel;

		colors[ImGuiCol_FrameBg] = field;
		colors[ImGuiCol_FrameBgHovered] = GetGray(0.09f);
		colors[ImGuiCol_FrameBgActive] = field;
		colors[ImGuiCol_CheckMark] = blue;
		colors[ImGuiCol_SliderGrab] = blue;
		colors[ImGuiCol_SliderGrabActive] = blue;
		colors[ImGuiCol_Button] = header;
		colors[ImGuiCol_ButtonHovered] = hovered;
		colors[ImGuiCol_ButtonActive] = field;

		colors[ImGuiCol_Header] = darkBlue; // The selected row
		colors[ImGuiCol_HeaderHovered] = GetGray(0.22f);
		colors[ImGuiCol_HeaderActive] = blue;
		colors[ImGuiCol_TableHeaderBg] = header;
		colors[ImGuiCol_TableBorderLight] = background;
		colors[ImGuiCol_TableBorderStrong] = background;
		colors[ImGuiCol_TableRowBg] = GetGray(0.1f);
		colors[ImGuiCol_TableRowBgAlt] = GetGray(0.115f);

		colors[ImGuiCol_ModalWindowDimBg] = { 0.f, 0.f, 0.f, 0.5f };
		colors[ImGuiCol_ScrollbarBg] = GetGray(0.1f);
		colors[ImGuiCol_ScrollbarGrab] = hovered;
		colors[ImGuiCol_ScrollbarGrabHovered] = GetGray(0.45f);
		colors[ImGuiCol_ScrollbarGrabActive] = GetGray(0.5f);
	}

	void SetLook(float scale)
	{
		ImGuiStyle& style{ ImGui::GetStyle() };
		SetColors(style);
		style.WindowPadding = { 6.f, 6.f };
		style.FramePadding = { 6.f, 4.f };
		style.ItemSpacing = { 6.f, 4.f };
		style.FrameRounding = 3.f;
		style.GrabRounding = 3.f;
		style.PopupRounding = 3.f;
		style.TabRounding = 4.f;
		style.TabBarOverlineSize = 2.f;
		style.WindowRounding = 0.f; // A panel outside of the window is a window itself, which has corners
		style.WindowBorderSize = 0.f;
		style.ScrollbarSize = 12.f;
		style.WindowMenuButtonPosition = ImGuiDir_None;
		style.ScaleAllSizes(scale);

		// The code font comes with ImGui, and Roboto has the letters that it misses
		ImFontAtlas* pFonts{ ImGui::GetIO().Fonts };
		pFonts->AddFontFromFileTTF(TYCHE_EDITOR_FONT);
		pFonts->AddFontDefaultVector();
		ImFontConfig missing{};
		missing.MergeMode = true;
		pFonts->AddFontFromFileTTF(TYCHE_EDITOR_FONT, 0.f, &missing);
		style.FontSizeBase = 15.f;
	}
}

ImGuiLayer::ImGuiLayer(SDL_Window* pWindow)
	: m_pWindow{ pWindow }
	, m_pDevice{ SDL_GetGPURendererDevice(Renderer::GetInstance().GetSDLRenderer()) }
	, m_LayoutFile{ (GetProgramFolder() / "EditorLayout.ini").string() }
{
	if (!m_pDevice || !SDL_ClaimWindowForGPUDevice(m_pDevice, m_pWindow))
		throw std::runtime_error(std::string("Failed to draw the editor on the graphics card: ") + SDL_GetError());

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io{ ImGui::GetIO() };
	io.IniFilename = m_LayoutFile.c_str();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable; // Panels can leave the window
	io.ConfigDpiScaleFonts = true;
	io.ConfigDpiScaleViewports = true;
	SetLook(SDL_GetWindowDisplayScale(m_pWindow));

	ImGui_ImplSDL3_InitForSDLGPU(m_pWindow);
	ImGui_ImplSDLGPU3_InitInfo info{};
	info.Device = m_pDevice;
	info.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(m_pDevice, m_pWindow);
	ImGui_ImplSDLGPU3_Init(&info);
}

ImGuiLayer::~ImGuiLayer()
{
	SDL_WaitForGPUIdle(m_pDevice);
	ImGui_ImplSDLGPU3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();
	SDL_ReleaseWindowFromGPUDevice(m_pDevice, m_pWindow);
}

void ImGuiLayer::ProcessEvent(const SDL_Event& event) const
{
	ImGui_ImplSDL3_ProcessEvent(&event);
}

void ImGuiLayer::BeginFrame() const
{
	ImGui_ImplSDLGPU3_NewFrame();
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();
}

void ImGuiLayer::EndFrame() const
{
	ImGui::Render();
	Render();

	// The panels that are outside of the window
	ImGui::UpdatePlatformWindows();
	ImGui::RenderPlatformWindowsDefault();
}

void ImGuiLayer::Render() const
{
	SDL_GPUCommandBuffer* pCommands{ SDL_AcquireGPUCommandBuffer(m_pDevice) };
	SDL_GPUTexture* pWindowTexture{};
	SDL_WaitAndAcquireGPUSwapchainTexture(pCommands, m_pWindow, &pWindowTexture, nullptr, nullptr); // Also waits for the screen

	// There is nothing to draw on while the window is minimized
	if (pWindowTexture)
	{
		ImDrawData* pDrawData{ ImGui::GetDrawData() };
		ImGui_ImplSDLGPU3_PrepareDrawData(pDrawData, pCommands);

		SDL_GPUColorTargetInfo target{};
		target.texture = pWindowTexture;
		target.load_op = SDL_GPU_LOADOP_CLEAR;
		target.store_op = SDL_GPU_STOREOP_STORE;
		SDL_GPURenderPass* pPass{ SDL_BeginGPURenderPass(pCommands, &target, 1, nullptr) };
		ImGui_ImplSDLGPU3_RenderDrawData(pDrawData, pCommands, pPass);
		SDL_EndGPURenderPass(pPass);
	}
	SDL_SubmitGPUCommandBuffer(pCommands);

	if (!pWindowTexture)
	{
		constexpr int minimizedFrameTime{ 10 };
		SDL_Delay(minimizedFrameTime);
	}
}

void ImGuiLayer::ShowPixelArt(SDL_Texture* pTexture, const glm::vec2& position, const glm::vec2& size)
{
	ShowPixelArt(pTexture, { 0, 0, pTexture->w, pTexture->h }, position, size);
}

void ImGuiLayer::ShowPixelArt(SDL_Texture* pTexture, const Rect& part, const glm::vec2& position, const glm::vec2& size)
{
	void* pGPUTexture{ SDL_GetPointerProperty(SDL_GetTextureProperties(pTexture), SDL_PROP_TEXTURE_GPU_TEXTURE_POINTER, nullptr) };
	const ImGuiPlatformIO& platform{ ImGui::GetPlatformIO() };
	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };

	const glm::vec2 textureSize{ pTexture->w, pTexture->h };
	const glm::vec2 start{ glm::vec2{ part.x, part.y } / textureSize };
	const glm::vec2 end{ glm::vec2{ part.x + part.w, part.y + part.h } / textureSize };
	const glm::vec2 scale{ size / glm::vec2{ part.w, part.h } };
	const bool isSharp{ scale == glm::round(scale) };
	pDrawList->AddCallback(isSharp ? platform.DrawCallback_SetSamplerNearest : platform.DrawCallback_SetSamplerLinear);
	pDrawList->AddImage(reinterpret_cast<ImTextureID>(pGPUTexture), { position.x, position.y }, { position.x + size.x, position.y + size.y }, { start.x, start.y }, { end.x, end.y });
	pDrawList->AddCallback(platform.DrawCallback_SetSamplerLinear);
}

ImFont* ImGuiLayer::GetCodeFont()
{
	return ImGui::GetIO().Fonts->Fonts[1]; // The first one is for everything else
}
