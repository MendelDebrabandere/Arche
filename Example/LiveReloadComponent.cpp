#include "LiveReloadComponent.h"

#include <exception>

#include "Arche/Core/Platform.h"
#include "Arche/Core/ResourceManager.h"
#include "Arche/Core/Timer.h"
#include "Arche/Dialogue/DialogueComponent.h"

using namespace arche;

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
