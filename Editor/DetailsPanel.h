#pragma once
#include <string>

namespace tyche
{
	class GameObject;
	class PropertyList;
	class SceneEditor;

	/**
	 * Every value of the selected object, in a category for each component. It knows no component by itself:
	 * all of it comes from what they list in DescribeProperties.
	 */
	class DetailsPanel final
	{
	public:
		static constexpr const char* Name{ "Details" };

		void Show(SceneEditor& editor);

	private:
		void ShowObject(SceneEditor& editor, GameObject& object);
		void ShowCategory(SceneEditor& editor, const GameObject& object, const std::string& label, const std::string& component, const PropertyList& properties);
	};
}
