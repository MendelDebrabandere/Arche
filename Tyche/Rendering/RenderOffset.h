#pragma once
#include "Tyche/Rendering/Renderer.h"

namespace tyche
{
	/**
	 * Moves everything that is drawn while it exists, so that a whole page can slide in.
	 */
	class RenderOffset final
	{
	public:
		explicit RenderOffset(const glm::vec2& offset)
		{
			Renderer::GetInstance().SetCameraPosition(m_CameraPosition - offset);
		}
		~RenderOffset() { Renderer::GetInstance().SetCameraPosition(m_CameraPosition); }

		RenderOffset(const RenderOffset& other) = delete;
		RenderOffset(RenderOffset&& other) = delete;
		RenderOffset& operator=(const RenderOffset& other) = delete;
		RenderOffset& operator=(RenderOffset&& other) = delete;

	private:
		const glm::vec2 m_CameraPosition{ Renderer::GetInstance().GetCameraPosition() };
	};
}
