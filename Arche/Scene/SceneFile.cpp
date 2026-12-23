#include "Arche/Scene/SceneFile.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Arche/Scene/ComponentRegistry.h"
#include "Arche/Scene/PropertyList.h"
#include "Arche/Scene/Scene.h"

using namespace arche;

namespace
{
	struct Line
	{
		int Number{};
		size_t Depth{}; // The number of tabs in front of it
		std::string Name{};
		std::string Text{}; // Everything after the name
	};

	const std::array<std::string, 4> g_LayerNames{ "Background", "World", "Foreground", "Interface" };

	void SetLayer(GameObject& object, const std::string& name)
	{
		const auto it{ std::ranges::find(g_LayerNames, name) };
		if (it == g_LayerNames.end())
			throw std::runtime_error("there is no layer called " + name);

		object.SetRenderLayer(static_cast<RenderLayer>(it - g_LayerNames.begin()));
	}

	PropertyList Describe(Scene& scene)
	{
		PropertyList properties{};
		properties.Add("ambient_light", scene.GetAmbientLight(), [&scene](const Color& color) { scene.SetAmbientLight(color); });
		return properties;
	}

	PropertyList Describe(GameObject& object)
	{
		PropertyList properties{};
		properties.Add("position", object.GetTransform()->GetLocalPosition(), [&object](const glm::vec2& position) { object.GetTransform()->SetLocalPosition(position); });
		properties.Add("layer", g_LayerNames.at(static_cast<size_t>(object.GetRenderLayer())), [&object](const std::string& name) { SetLayer(object, name); });
		properties.Add("scroll_factor", object.GetScrollFactor(), [&object](float factor) { object.SetScrollFactor(factor); });
		properties.Add("visible", object.IsVisible(), [&object](bool isVisible) { object.SetVisible(isVisible); });
		return properties;
	}

	PropertyList Describe(Component& component)
	{
		PropertyList properties{};
		component.DescribeProperties(properties);
		return properties;
	}

	class Reader final
	{
	public:
		explicit Reader(const std::filesystem::path& path)
			: m_Path{ path }
		{
			std::ifstream file{ path };
			if (!file)
				throw std::runtime_error("Failed to open the scene " + path.string());

			std::string text{};
			for (int number{ 1 }; std::getline(file, text); ++number)
				AddLine(text, number);
		}

		void Read(Scene& scene)
		{
			const PropertyList properties{ Describe(scene) };
			while (HasLine(0))
			{
				const Line& line{ m_Lines[m_Next++] };
				if (line.Name == "object")
					ReadObject(*scene.CreateGameObject(), line);
				else
					Set(properties, line);
			}
			CheckDepth();
		}

	private:
		void AddLine(std::string text, int number)
		{
			text.erase(text.find_last_not_of(" \t\r") + 1);
			const size_t depth{ text.find_first_not_of('\t') };
			if (depth == std::string::npos || text.compare(depth, 2, "//") == 0) return;

			const size_t space{ text.find(' ', depth) };
			const std::string rest{ space == std::string::npos ? "" : text.substr(space + 1) };
			m_Lines.push_back({ number, depth, text.substr(depth, space - depth), rest });
		}

		bool HasLine(size_t depth) const
		{
			return m_Next < m_Lines.size() && m_Lines[m_Next].Depth == depth;
		}

		void ReadObject(GameObject& object, const Line& objectLine)
		{
			object.SetName(objectLine.Text);

			const PropertyList properties{ Describe(object) };
			while (HasLine(objectLine.Depth + 1))
			{
				const Line& line{ m_Lines[m_Next++] };
				if (line.Name == "object")
					ReadObject(*object.CreateGameObject(), line);
				else if (line.Name == "component")
					ReadComponent(object, line);
				else
					Set(properties, line);
			}
			CheckDepth();
		}

		void ReadComponent(GameObject& object, const Line& componentLine)
		{
			Component* pComponent{};
			Try(componentLine, [&] { pComponent = ComponentRegistry::GetInstance().Add(object, componentLine.Text); });

			const PropertyList properties{ Describe(*pComponent) };
			while (HasLine(componentLine.Depth + 1))
				Set(properties, m_Lines[m_Next++]);
			CheckDepth();
		}

		// After reading everything that belongs to something, the next line can't be deeper
		void CheckDepth() const
		{
			if (m_Next < m_Lines.size() && m_Next > 0 && m_Lines[m_Next].Depth > m_Lines[m_Next - 1].Depth)
				Try(m_Lines[m_Next], [] { throw std::runtime_error("has too many tabs in front of it"); });
			if (m_Next == 0 && !m_Lines.empty())
				Try(m_Lines[0], [] { throw std::runtime_error("has too many tabs in front of it"); });
		}

		void Set(const PropertyList& properties, const Line& line) const
		{
			Try(line, [&]
				{
					const PropertyList::Property* pProperty{ properties.Find(line.Name) };
					if (!pProperty)
						throw std::runtime_error("doesn't exist here");
					pProperty->Set(line.Text);
				});
		}

		template <typename Function>
		void Try(const Line& line, const Function& function) const
		{
			try
			{
				function();
			}
			catch (const std::exception& error)
			{
				throw std::runtime_error(m_Path.filename().string() + " line " + std::to_string(line.Number) + ": " + line.Name + ": " + error.what());
			}
		}

		std::filesystem::path m_Path{};
		std::vector<Line> m_Lines{};
		size_t m_Next{};
	};

	class Writer final
	{
	public:
		explicit Writer(const std::filesystem::path& path)
			: m_File{ path }
		{
			if (!m_File)
				throw std::runtime_error("Failed to save the scene " + path.string());
		}

		void Write(const Scene& scene)
		{
			// Describing something also makes it possible to change it, but here nothing does
			WriteProperties(Describe(const_cast<Scene&>(scene)), Describe(m_Defaults), 0);
			for (const auto& pObject : scene.GetAllObjects())
				WriteObject(*pObject, 0);
		}

	private:
		void WriteObject(GameObject& object, size_t depth)
		{
			if (object.IsMarkedAsDead() || !object.IsSaved()) return;

			if (depth == 0)
				m_File << '\n';
			WriteLine("object", object.GetName(), depth);
			GameObject* pDefault{ m_Defaults.CreateGameObject() };
			WriteProperties(Describe(object), Describe(*pDefault), depth + 1);

			for (const auto& pComponent : object.GetComponents())
			{
				if (pComponent.get() == object.GetTransform()) continue;

				const auto& registry{ ComponentRegistry::GetInstance() };
				const std::string& name{ registry.GetName(*pComponent) };
				WriteLine("component", name, depth + 1);
				WriteProperties(Describe(*pComponent), Describe(*registry.Add(*pDefault, name)), depth + 2);
			}
			for (const auto& pChild : object.GetChildren())
				WriteObject(*pChild, depth + 1);
		}

		// Only what is different from normal, so that the file stays short
		void WriteProperties(const PropertyList& properties, const PropertyList& defaults, size_t depth)
		{
			for (const PropertyList::Property& property : properties.GetAll())
			{
				const PropertyList::Property* pDefault{ defaults.Find(property.Name) };
				if (!pDefault || pDefault->Text != property.Text)
					WriteLine(property.Name, property.Text, depth);
			}
		}

		void WriteLine(const std::string& name, const std::string& text, size_t depth)
		{
			m_File << std::string(depth, '\t') << name << (text.empty() ? "" : " ") << text << '\n';
		}

		std::ofstream m_File{};
		Scene m_Defaults{ "Defaults" };
	};
}

void arche::LoadScene(Scene& scene, const std::filesystem::path& file)
{
	Reader{ file }.Read(scene);
}

void arche::SaveScene(const Scene& scene, const std::filesystem::path& file)
{
	Writer{ file }.Write(scene);
}
