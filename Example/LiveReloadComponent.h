#pragma once
#include "Arche/Core/FileWatcher.h"
#include "Arche/Scene/Component.h"

namespace arche
{
	class DialogueComponent;
}

/**
 * Shows a picture or the conversation again as soon as its file is saved, without starting the example again.
 * These are the files in the Data folder next to the program, which building the example copies there.
 */
class LiveReloadComponent final : public arche::Component
{
public:
	LiveReloadComponent();
	void SetDialogue(arche::DialogueComponent* pDialogue) { m_pDialogue = pDialogue; }

	void Update() override;

private:
	void Reload(const std::string& file) const;

	arche::FileWatcher m_Watcher;
	arche::DialogueComponent* m_pDialogue{};
};
