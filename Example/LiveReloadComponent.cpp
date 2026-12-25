#include "LiveReloadComponent.h"

#include <exception>

#include "Tyche/Core/Platform.h"
#include "Tyche/Core/ResourceManager.h"
#include "Tyche/Core/Timer.h"
#include "Tyche/Dialogue/DialogueComponent.h"

using namespace tyche;

LiveReloadComponent::LiveReloadComponent()
	: m_Watcher{ ResourceManager::GetInstance().GetFullPath("") }
{
}

void LiveReloadComponent::Update()
{
	for (const std::string& file : m_Watcher.GetChanges(Time::GetInstance().GetDelta()))
	{
		try
		{
			Reload(file);
		}
		catch (const std::exception& error)
		{
			ShowError("The example goes on with the old version", error.what());
		}
	}
}

void LiveReloadComponent::Reload(const std::string& file) const
{
	auto& resources{ ResourceManager::GetInstance() };
	resources.Reload(file);
	if (file == "garden.txt")
		m_pDialogue->ReplaceScript(DialogueScript{ { resources.GetFullPath(file) } });
}
