#pragma once
#include <glm/vec2.hpp>

namespace tyche
{
	class Camera;

	// How something sounds from where the camera is
	struct Hearing
	{
		float Pan{}; // For the SoundDetails
		float Volume{ 1.f }; // From 0 to 1
	};

	// Something at the edge of the screen comes from the side. Further away it fades, until nobody can hear it anymore.
	Hearing Hear(const Camera& camera, const glm::vec2& position);
}
