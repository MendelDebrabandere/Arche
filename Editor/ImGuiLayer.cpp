#include "Editor/ImGuiLayer.h"

#include <filesystem>
#include <stdexcept>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>

#include "Arche/Core/Platform.h"
#include "Arche/Rendering/Renderer.h"

using namespace arche;

namespace
{
	void SetLook(float scale)
	{
		ImGui::StyleColorsDark();

		ImGuiStyle& style{ ImGui::GetStyle() };
		style.FrameRounding = 3.f;
		style.GrabRounding = 3.f;
		style.TabRounding = 3.f;
		style.WindowRounding = 0.f; // A panel outside of the window is a window itself, which has corners
		style.ScaleAllSizes(scale);

		constexpr ImVec4 dark{ 0.05f, 0.05f, 0.06f, 1.f };
		constexpr ImVec4 panel{ 0.09f, 0.09f, 0.1f, 1.f };
		style.Colors[ImGuiCol_WindowBg] = panel;
		style.Colors[ImGuiCol_MenuBarBg] = dark;
		style.Colors[ImGuiCol_TitleBg] = dark;
		style.Colors[ImGuiCol_TitleBgActive] = dark;
		style.Colors[ImGuiCol_DockingEmptyBg] = dark;

		// The font of Windows itself, so the editor looks like the other programs on the computer
		constexpr const char* font{ "C:/Windows/Fonts/segoeui.ttf" };
		if (std::filesystem::exists(font))
			ImGui::GetIO().Fonts->AddFontFromFileTTF(font);
		else
			ImGui::GetIO().Fonts->AddFontDefaultVector();
		style.FontSizeBase = 18.f;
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

void ImGuiLayer::ShowPixelArt(SDL_Texture* pTexture, const glm::vec2& size)
{
	void* pGPUTexture{ SDL_GetPointerProperty(SDL_GetTextureProperties(pTexture), SDL_PROP_TEXTURE_GPU_TEXTURE_POINTER, nullptr) };
	const ImGuiPlatformIO& platform{ ImGui::GetPlatformIO() };
	ImDrawList* pDrawList{ ImGui::GetWindowDrawList() };

	pDrawList->AddCallback(platform.DrawCallback_SetSamplerNearest);
	ImGui::Image(reinterpret_cast<ImTextureID>(pGPUTexture), { size.x, size.y });
	pDrawList->AddCallback(platform.DrawCallback_SetSamplerLinear);
}
