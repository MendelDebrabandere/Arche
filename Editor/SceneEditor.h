#pragma once
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <glm/vec2.hpp>

#include "Tyche/Scene/GameObjectHandle.h"
#include "Editor/EditHistory.h"
#include "Editor/SceneText.h"

namespace tyche
{
	class Scene;

	/**
	 * What the panels share: which object is selected, and every change to the objects that come from a scene file.
	 * It opens a scene without the game around it, so only what is in the file is there. It also follows which scenes the game
	 * loads, and gives it the text with the changes that aren't saved yet.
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

		// The component is empty for the object itself, which also has PropertyPath::Name. What was made in code can't change, because no file has it.
		bool CanEdit(const GameObject& object, const std::string& component = "") const;
		// A value that isn't allowed changes nothing, and then the message says why
		void Change(const GameObject& object, const std::string& component, const std::string& property, const std::string& value);
		void EndStep() { m_History.EndStep(); }

		// A new object with one component or none, which becomes selected. The properties are for the component.
		void Add(const std::string& name, const std::string& component, const std::map<std::string, std::string>& properties, const glm::vec2& position);
		// A new object that shows this image, with the middle of it at the position
		void AddImage(const std::string& file, const glm::vec2& position);
		// These work on the selected object
		bool CanChangeSelected() const { return GetSelected() && CanEdit(*GetSelected()); }
		void Duplicate();
		void Delete();

		void Undo();
		void Redo();
		bool CanUndo() const { return !m_IsLocked && m_History.GetNextUndo(); }
		bool CanRedo() const { return !m_IsLocked && m_History.GetNextRedo(); }

		bool HasUnsavedChanges() const;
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

		std::string ReadScene(const std::filesystem::path& file);
		void OnSceneLoaded(const Scene& scene, const std::filesystem::path& file);
		void AddObject(GameObject& object, const std::vector<size_t>& ids);
		void AddBlock(const SceneText::Block& block);
		void OpenFileOf(const EditCommand& command);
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
