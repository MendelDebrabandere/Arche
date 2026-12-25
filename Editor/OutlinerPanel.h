#pragma once
#include <string>

namespace tyche
{
	class GameObject;
	class SceneEditor;

	/**
	 * A list of every object in the scene, with children below their parent.
	 */
	class OutlinerPanel final
	{
	public:
		static constexpr const char* Name{ "Outliner" };

		void Show(SceneEditor& editor);

	private:
		void ShowObject(SceneEditor& editor, GameObject& object);
		bool IsFound(const GameObject& object) const;

		std::string m_Search{};
		const GameObject* m_pLastSelected{}; // Only to see that it is another one now
	};
}
