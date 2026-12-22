#pragma once
#include <memory>

#include "Arche/Core/ResourceManager.h"
#include "Arche/Rendering/Panel.h"
#include "Arche/Text/BitmapFont.h"

/**
 * The look of everything in the interface
 */
namespace style
{
	constexpr arche::PanelStyle Box{ .Outline = { 43, 37, 64, 255 }, .Border = { 255, 211, 92, 255 }, .Fill = { 255, 248, 231, 255 }, .Text = { 43, 37, 64, 255 } };
	constexpr arche::PanelStyle Choice{ .Outline = { 43, 37, 64, 255 }, .Border = { 205, 191, 174, 255 }, .Fill = { 255, 248, 231, 255 }, .Text = { 107, 91, 123, 255 } };

	inline std::shared_ptr<arche::BitmapFont> GetFont() { return arche::ResourceManager::GetInstance().LoadBitmapFont("font.png"); }
}
