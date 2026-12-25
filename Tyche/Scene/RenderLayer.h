#pragma once

namespace tyche
{
	// Layers are drawn in this order. Children are drawn together with their parent.
	enum class RenderLayer
	{
		Background,	// Drawn in the order the objects were created
		World,		// Objects lower on the screen are closer, so they are drawn in front
		Foreground,
		Interface	// Stays in place when the camera moves
	};
}
