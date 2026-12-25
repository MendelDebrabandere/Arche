#include "Editor/SceneEditor.h"

#include <stdexcept>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Scene/ComponentRegistry.h"
#include "Tyche/Scene/PropertyList.h"
#include "Tyche/Scene/Scene.h"
#include "Tyche/Scene/SceneFile.h"
#include "Tyche/Scene/SceneManager.h"

using namespace tyche;

namespace
{
	const PropertyList::Property& GetProperty(const PropertyList& properties, const std::string& name)
	{
		const PropertyList::Property* pProperty{ properties.Find(name) };
		if (!pProperty)
			throw std::runtime_error("There is no " + name);
		return *pProperty;
	}

	PropertyList Describe(GameObject& object, const std::string& componentName)
	{
		PropertyList properties{};
		if (componentName.empty())
			object.DescribeProperties(properties);

		for (const auto& pComponent : object.GetComponents())
		{
			if (!componentName.empty() && ComponentRegistry::GetInstance().FindName(*pComponent) == componentName)
				pComponent->DescribeProperties(properties);
		}
		return properties;
	}
}

SceneEditor::SceneEditor()
	: m_History{ [this](const PropertyPath& path, const std::string& value) { Apply(path, value); } }
{
	SetSceneLoadListener([this](const Scene& scene, const std::filesystem::path& file) { OnSceneLoaded(scene, file); });
}

SceneEditor::~SceneEditor()
{
	SetSceneLoadListener({});
}

void SceneEditor::Open(const std::string& file)
{
	m_File = file;
	Reopen();
}

void SceneEditor::Reopen()
{
	auto& sceneManager{ SceneManager::GetInstance() };
	sceneManager.RemoveAllScenes();
	Scene* pScene{ sceneManager.CreateScene(m_File) };
	sceneManager.SetActiveScene(pScene);
	Try([&] { LoadScene(*pScene, ResourceManager::GetInstance().GetFullPath(m_File)); });
}

void SceneEditor::OnSceneLoaded(const Scene& scene, const std::filesystem::path& file)
{
	for (const auto& pObject : scene.GetAllObjects())
		AddObject(*pObject);

	Try([&] { m_History.Reapply(file); });
}

void SceneEditor::AddObject(GameObject& object)
{
	if (object.GetSource())
	{
		LoadedObject& loaded{ m_Objects[*object.GetSource()] };
		loaded = { &object };
		for (const auto& pComponent : object.GetComponents())
			loaded.Components.insert(ComponentRegistry::GetInstance().FindName(*pComponent));

		if (m_SelectedSource == object.GetSource())
			m_Selected = &object;
	}
	for (const auto& pChild : object.GetChildren())
		AddObject(*pChild);
}

bool SceneEditor::CanEdit(const GameObject& object, const std::string& component) const
{
	if (m_IsLocked || !object.GetSource()) return false;

	const auto it{ m_Objects.find(*object.GetSource()) };
	return it != m_Objects.end() && (component.empty() || it->second.Components.contains(component));
}

void SceneEditor::Change(const GameObject& object, const std::string& component, const std::string& property, const std::string& value)
{
	if (!CanEdit(object, component)) return;

	Try([&]
		{
			const PropertyPath path{ *object.GetSource(), component, property };
			m_Files.try_emplace(path.Object.File, path.Object.File);
			m_History.Change(path, GetValue(path), value);
		});
}

void SceneEditor::Undo()
{
	if (CanUndo())
		Try([this] { m_History.Undo(); });
}

void SceneEditor::Redo()
{
	if (CanRedo())
		Try([this] { m_History.Redo(); });
}

bool SceneEditor::Save()
{
	return Try([this]
		{
			m_History.EndStep();
			for (auto& [file, savedText] : m_Files)
			{
				SceneText text{ savedText };
				for (const auto& [path, value] : m_History.GetValues())
				{
					if (path.Object.File == file && value.Current != value.Saved)
						text.Set(path, value.Current);
				}
				text.Save();
				savedText = text;
			}
			m_History.MarkSaved();
		});
}

void SceneEditor::Apply(const PropertyPath& path, const std::string& value) const
{
	const PropertyList properties{ Describe(FindObject(path.Object), path.Component) };
	GetProperty(properties, path.Property).Set(value);
}

std::string SceneEditor::GetValue(const PropertyPath& path) const
{
	const PropertyList properties{ Describe(FindObject(path.Object), path.Component) };
	return GetProperty(properties, path.Property).Text;
}

GameObject& SceneEditor::FindObject(const SceneSource& source) const
{
	const auto it{ m_Objects.find(source) };
	GameObject* pObject{ it == m_Objects.end() ? nullptr : it->second.Object.Get() };
	if (!pObject)
		throw std::runtime_error("The object isn't there anymore");
	return *pObject;
}

bool SceneEditor::Try(const std::function<void()>& function)
{
	m_Message.clear();
	try
	{
		function();
	}
	catch (const std::exception& error)
	{
		m_Message = error.what();
	}
	return m_Message.empty();
}
