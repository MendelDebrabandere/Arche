#pragma once
#include "Tyche/Core/FileWatcher.h"
#include "Tyche/Scene/Component.h"

namespace tyche
{
	class DialogueComponent;
}

/**
 * Shows a picture or the conversation again as soon as its file is saved, without starting the example again.
 * These are the files in the Data folder next to the program, which building the example copies there.
 */
class LiveReloadComponent final : public tyche::Component
{
public:
	LiveReloadComponent();
	void SetDialogue(tyche::DialogueComponent* pDialogue) { m_pDialogue = pDialogue; }

	void Update() override;

private:
	void Reload(const std::string& file) const;

	tyche::FileWatcher m_Watcher;
	tyche::DialogueComponent* m_pDialogue{};
};
