#pragma once
#include <functional>
#include <map>
#include <set>
#include <string>

#include "Tyche/Scene/GameObjectHandle.h"
#include "Editor/EditHistory.h"
#include "Editor/SceneText.h"

namespace tyche
{
	class Scene;

	/**
	 * What the panels share: which object is selected, and every change to the objects that come from a scene file.
	 * It opens a scene without the game around it, so only what is in the file is there. It also follows which scenes the game
	 * loads, and gives those the changes that aren't saved yet.
	 */
	class SceneEditor final
	{
	public:
		SceneEditor();
		~SceneEditor();

		SceneEditor(const SceneEditor& other) = delete;
		SceneEditor(SceneEditor&& other) = delete;
		SceneEditor& operator=(const SceneEditor& other) = delete;
		SceneEditor& operator=(SceneEditor&& other) = delete;

		// A file in the data folder, such as "garden.scene"
		void Open(const std::string& file);
		// Opens the same one again, for when all scenes are gone
		void Reopen();
		const std::string& GetFile() const { return m_File; }

		// Something from a scene file stays selected when the game is made again
		void Select(GameObject* pObject) { m_Selected = pObject; m_SelectedSource = pObject ? pObject->GetSource() : std::nullopt; }
		// Returns nullptr when nothing is selected
		GameObject* GetSelected() const { return m_Selected.Get(); }

		// While the game plays, nothing can change
		void SetLocked(bool isLocked) { m_IsLocked = isLocked; }
		bool IsLocked() const { return m_IsLocked; }

		// The component is empty for the object itself. What was made in code can't change, because no file has it.
		bool CanEdit(const GameObject& object, const std::string& component = "") const;
		// A value that isn't allowed changes nothing, and then the message says why
		void Change(const GameObject& object, const std::string& component, const std::string& property, const std::string& value);
		void EndStep() { m_History.EndStep(); }

		void Undo();
		void Redo();
		bool CanUndo() const { return !m_IsLocked && m_History.CanUndo(); }
		bool CanRedo() const { return !m_IsLocked && m_History.CanRedo(); }

		bool HasUnsavedChanges() const { return m_History.HasUnsavedChanges(); }
		// Returns false when it didn't work, and then the message says why
		bool Save();

		void ShowError(const std::string& message) { m_Message = message; }
		// What went wrong last, or empty
		const std::string& GetMessage() const { return m_Message; }

	private:
		struct LoadedObject
		{
			GameObjectHandle Object{};
			std::set<std::string> Components{}; // Only those from the file
		};

		void OnSceneLoaded(const Scene& scene, const std::filesystem::path& file);
		void AddObject(GameObject& object);
		void Apply(const PropertyPath& path, const std::string& value) const;
		std::string GetValue(const PropertyPath& path) const;
		GameObject& FindObject(const SceneSource& source) const;
		bool Try(const std::function<void()>& function);

		std::string m_File{};
		EditHistory m_History;
		std::map<SceneSource, LoadedObject> m_Objects{};
		std::map<std::filesystem::path, SceneText> m_Files{};

		GameObjectHandle m_Selected{};
		std::optional<SceneSource> m_SelectedSource{};
		bool m_IsLocked{};
		std::string m_Message{};
	};
}
