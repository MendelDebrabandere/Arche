#pragma once
#include <optional>
#include <string>
#include <glm/common.hpp>
#include <glm/vec2.hpp>

#include "Tyche/Core/Rect.h"

namespace tyche
{
	class GameObject;
	class Scene;
	class SceneEditor;

	/**
	 * Shows the game. Before Play it is also the place to select objects and move them, with a camera of its own that can go
	 * anywhere and zoom. Play shows what the camera of the game sees.
	 */
	class ViewportPanel final
	{
	public:
		static constexpr const char* Name{ "Viewport" };

		enum class Tool { Select, Move };

		explicit ViewportPanel(const glm::ivec2& resolution);

		void Show(SceneEditor& editor);

		void SetTool(Tool tool) { m_Tool = tool; }
		Tool GetTool() const { return m_Tool; }

		// Shows the whole place, as large as it fits
		void ShowAll();

		// The middle of what it shows, in the world
		glm::vec2 GetCenter() const { return glm::round(m_CameraPosition + m_Room / m_Zoom / 2.f); }

		// The game only hears the keyboard while this is selected
		bool IsFocused() const { return m_IsFocused; }

		// Call this before drawing the game. It decides which part of the world ends up in the picture.
		void PrepareView(bool isPlaying);

	private:
		// Which way the mouse moves the object
		struct Drag
		{
			glm::vec2 Axes{};
			glm::vec2 StartMouse{};
			glm::vec2 StartPosition{};
		};

		void PrepareGameView();
		void PrepareEditView();
		void FitCamera(const FloatRect& area);

		glm::vec2 ShowPicture();
		void MoveCamera(const glm::vec2& corner);
		void HandleMouse(SceneEditor& editor, const glm::vec2& corner);
		void HandleDrop(SceneEditor& editor, const glm::vec2& corner) const;
		void HandleKeys(const SceneEditor& editor);
		void ShowMarkers(const glm::vec2& corner) const;
		GameObject* FindObject(const Scene& scene, const glm::vec2& mouse) const;
		void DragObject(SceneEditor& editor, const glm::vec2& mouse) const;
		void ShowSelection(const SceneEditor& editor, const glm::vec2& corner) const;
		void FocusOn(const GameObject& object);
		GameObject* GetSelected(const SceneEditor& editor) const;
		bool CanMove(const SceneEditor& editor) const;
		glm::vec2 GetMouse(const glm::vec2& corner) const;

		glm::ivec2 m_GameResolution{};
		glm::vec2 m_Room{}; // The size of the panel
		glm::ivec2 m_Resolution{ 1, 1 }; // Of the picture that is showing
		float m_Scale{ 1.f }; // How many times larger the picture is on the screen
		bool m_IsFocused{};

		// Only while editing
		std::string m_File{}; // Another scene starts with everything in view
		glm::vec2 m_CameraPosition{};
		float m_Zoom{ 1.f };
		bool m_IsShowingAll{ true }; // Until someone looks around, also when the panel gets another size
		std::optional<FloatRect> m_AllArea{};

		Tool m_Tool{ Tool::Move };
		std::optional<Drag> m_Drag{};
	};
}
