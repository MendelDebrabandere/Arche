#include "Editor/SceneEditor.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <glm/common.hpp>

#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Rendering/Texture2D.h"
#include "Tyche/Scene/ComponentRegistry.h"
#include "Tyche/Scene/PropertyList.h"
#include "Tyche/Scene/Scene.h"
#include "Tyche/Scene/SceneFile.h"
#include "Tyche/Scene/SceneManager.h"
#include "Editor/SceneCommands.h"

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
		{
			properties.Add(PropertyPath::Name, object.GetName(), [&object](const std::string& name) { object.SetName(name); });
			object.DescribeProperties(properties);
		}

		for (const auto& pComponent : object.GetComponents())
		{
			if (!componentName.empty() && ComponentRegistry::GetInstance().FindName(*pComponent) == componentName)
				pComponent->DescribeProperties(properties);
		}
		return properties;
	}
}

SceneEditor::SceneEditor()
{
	SetSceneLoadHooks({
		.Read = [this](const std::filesystem::path& file) { return ReadScene(file); },
		.OnLoaded = [this](const Scene& scene, const std::filesystem::path& file) { OnSceneLoaded(scene, file); } });
}

SceneEditor::~SceneEditor()
{
	SetSceneLoadHooks({});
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

std::string SceneEditor::ReadScene(const std::filesystem::path& file)
{
	const auto it{ m_Files.try_emplace(file, file).first };

	// Someone can also change the file in another program
	if (!it->second.HasChanges() && it->second.IsOutdated())
	{
		m_History.Clear();
		it->second = SceneText{ file };
	}
	return it->second.GetText();
}

void SceneEditor::OnSceneLoaded(const Scene& scene, const std::filesystem::path& file)
{
	std::erase_if(m_Objects, [&file](const auto& pair) { return pair.first.File == file; });
	const std::vector<size_t> ids{ m_Files.at(file).GetObjectIds() };
	for (const auto& pObject : scene.GetAllObjects())
		AddObject(*pObject, ids);
}

void SceneEditor::AddObject(GameObject& object, const std::vector<size_t>& ids)
{
	if (object.GetSource())
	{
		// The file counts from the start again each time, and here an object keeps its number
		const SceneSource source{ object.GetSource()->File, ids.at(object.GetSource()->Id) };
		object.SetSource(source);

		LoadedObject& loaded{ m_Objects[source] };
		loaded = { &object };
		for (const auto& pComponent : object.GetComponents())
			loaded.Components.insert(ComponentRegistry::GetInstance().FindName(*pComponent));

		if (m_SelectedSource == source)
			m_Selected = &object;
	}
	for (const auto& pChild : object.GetChildren())
		AddObject(*pChild, ids);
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
			const PropertyList properties{ Describe(FindObject(path.Object), component) };
			const std::string before{ GetProperty(properties, property).Text };
			if (before == value) return;

			const auto apply = [this](const PropertyPath& changed, const std::string& newValue)
				{
					const PropertyList list{ Describe(FindObject(changed.Object), changed.Component) };
					GetProperty(list, changed.Property).Set(newValue);
				};
			m_History.Do(std::make_unique<ChangeValueCommand>(m_Files.at(path.Object.File), path, before, value, apply));
		});
}

void SceneEditor::Add(const std::string& name, const std::string& component, const std::map<std::string, std::string>& properties, const glm::vec2& position)
{
	const auto it{ m_Files.find(ResourceManager::GetInstance().GetFullPath(m_File)) };
	if (m_IsLocked || it == m_Files.end()) return;

	std::vector<std::string> lines{ "object " + name, "\tposition " + ToText(position), "\tlayer World" };
	if (!component.empty())
		lines.push_back("\tcomponent " + component);
	for (const auto& [property, value] : properties)
		lines.push_back("\t\t" + property + " " + value);
	Try([&] { AddBlock(it->second.CreateObject(lines)); });
}

void SceneEditor::AddImage(const std::string& file, const glm::vec2& position)
{
	Try([&]
		{
			// An object stands on its position, so that whoever is lower on the screen is drawn in front
			const glm::vec2 size{ ResourceManager::GetInstance().LoadTexture(file)->GetSize() };
			const glm::vec2 offset{ glm::floor(glm::vec2{ -size.x / 2.f, -size.y }) };
			Add(std::filesystem::path{ file }.stem().string(), "Sprite", { { "texture", file }, { "offset", ToText(offset) } }, glm::round(position - offset - size / 2.f));
		});
}

void SceneEditor::Duplicate()
{
	if (!CanChangeSelected()) return;

	Try([this]
		{
			const GameObject& object{ *GetSelected() };
			const glm::vec2 besideIt{ 10.f, 10.f };
			const std::string position{ ToText(object.GetTransform()->GetLocalPosition() + besideIt) };

			// The copy gets its own place in the block itself, so that all of this is one step
			SceneText& text{ m_Files.at(m_SelectedSource->File) };
			SceneText::Block block{ text.CopyObject(m_SelectedSource->Id) };
			text.Insert(block);
			const auto itId{ std::ranges::find_if(block.Lines, [](const SceneText::Line& line) { return line.ObjectId.has_value(); }) };
			const size_t id{ *itId->ObjectId };
			text.SetValue({ { m_SelectedSource->File, id }, "", "position" }, position);
			const SceneText::Block moved{ text.GetObject(id) };
			text.Remove(moved);
			AddBlock(moved);
		});
}

void SceneEditor::Delete()
{
	if (!CanChangeSelected()) return;

	Try([this]
		{
			const SceneSource source{ *m_SelectedSource };
			SceneText& text{ m_Files.at(source.File) };
			Select(nullptr);
			m_History.EndStep();
			m_History.Do(std::make_unique<AddObjectCommand>(text, source.File, text.GetObject(source.Id), AddObjectCommand::Kind::Delete, [this] { Reopen(); }));
			m_History.EndStep();
		});
}

void SceneEditor::AddBlock(const SceneText::Block& block)
{
	const auto itFile{ m_Files.find(ResourceManager::GetInstance().GetFullPath(m_File)) };
	m_History.EndStep();
	m_History.Do(std::make_unique<AddObjectCommand>(itFile->second, itFile->first, block, AddObjectCommand::Kind::Add, [this] { Reopen(); }));
	m_History.EndStep();

	const auto itLine{ std::ranges::find_if(block.Lines, [](const SceneText::Line& line) { return line.ObjectId.has_value(); }) };
	Select(&FindObject({ itFile->first, *itLine->ObjectId }));
}

void SceneEditor::Undo()
{
	if (!CanUndo()) return;

	Try([this]
		{
			m_History.EndStep();
			if (const EditCommand* pCommand{ m_History.GetNextUndo() })
				OpenFileOf(*pCommand);
			m_History.Undo();
		});
}

void SceneEditor::Redo()
{
	if (!CanRedo()) return;

	Try([this]
		{
			OpenFileOf(*m_History.GetNextRedo());
			m_History.Redo();
		});
}

// Otherwise something would change where nobody can see it
void SceneEditor::OpenFileOf(const EditCommand& command)
{
	const std::filesystem::path folder{ ResourceManager::GetInstance().GetFullPath("") };
	const std::string file{ std::filesystem::relative(command.GetFile(), folder).generic_string() };
	if (file != m_File)
		Open(file);
}

bool SceneEditor::HasUnsavedChanges() const
{
	return std::ranges::any_of(m_Files, [](const auto& pair) { return pair.second.HasChanges(); });
}

bool SceneEditor::Save()
{
	return Try([this]
		{
			m_History.EndStep();
			for (auto& [file, text] : m_Files)
			{
				if (text.HasChanges())
					text.Save();
			}
		});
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
