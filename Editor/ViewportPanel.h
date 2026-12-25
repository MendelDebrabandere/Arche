#pragma once
#include <optional>
#include <glm/vec2.hpp>

namespace arche
{
	class GameObject;
	class SceneEditor;

	/**
	 * Shows the game. Before Play it is also the place to select objects, move them and look around.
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

		// How many whole times larger it shows the game
		int GetScale() const { return m_Scale; }
		// The game only hears the keyboard while this is selected
		bool IsFocused() const { return m_IsFocused; }

		// Call this before drawing the game, so that looking around shows right away
		void MoveCamera() const;

	private:
		// Which way the mouse moves the object
		struct Drag
		{
			glm::vec2 Axes{};
			glm::vec2 StartMouse{};
			glm::vec2 StartPosition{};
		};

		glm::vec2 ShowPicture();
		void HandleMouse(SceneEditor& editor, const glm::vec2& corner);
		void HandleKeys(const SceneEditor& editor);
		void DragObject(SceneEditor& editor, const glm::vec2& mouse) const;
		void ShowSelection(const SceneEditor& editor, const glm::vec2& corner) const;
		void FocusOn(const GameObject& object);
		GameObject* GetSelected(const SceneEditor& editor) const;
		bool CanMove(const SceneEditor& editor) const;
		glm::vec2 GetMouse(const glm::vec2& corner) const;

		glm::ivec2 m_Resolution{};
		int m_Scale{ 1 };
		bool m_IsFocused{};
		Tool m_Tool{ Tool::Move };
		std::optional<Drag> m_Drag{};
		std::optional<glm::vec2> m_CameraPosition{}; // Empty until someone looks around
	};
}
