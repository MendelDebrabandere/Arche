#pragma once
#include <filesystem>
#include <memory>
#include <vector>

namespace tyche
{
	/**
	 * Something that was done to a scene file, and how to take it back. This is the command pattern.
	 */
	class EditCommand
	{
	public:
		EditCommand() = default;
		virtual ~EditCommand() = default;

		EditCommand(const EditCommand& other) = delete;
		EditCommand(EditCommand&& other) = delete;
		EditCommand& operator=(const EditCommand& other) = delete;
		EditCommand& operator=(EditCommand&& other) = delete;

		virtual void Do() = 0;
		virtual void Undo() = 0;

		// Makes this one also do what the next one did, when that belongs to the same step. Returns false when it doesn't.
		virtual bool Merge(const EditCommand& /*next*/) { return false; }
		// Such as something that was dragged back to where it was
		virtual bool ChangesNothing() const { return false; }

		virtual const std::filesystem::path& GetFile() const = 0;
	};

	/**
	 * Keeps every command, so that it can be undone and done again.
	 */
	class EditHistory final
	{
	public:
		// Does it right away. When that throws an error, it isn't kept.
		// Until EndStep, commands that can merge become one step. Otherwise dragging would be a hundred steps.
		void Do(std::unique_ptr<EditCommand> pCommand);
		void EndStep();

		void Undo();
		void Redo();
		// What Undo and Redo would work on, or nullptr
		const EditCommand* GetNextUndo() const { return m_Count > 0 ? m_pCommands[m_Count - 1].get() : nullptr; }
		const EditCommand* GetNextRedo() const { return m_Count < m_pCommands.size() ? m_pCommands[m_Count].get() : nullptr; }

		void Clear();

	private:
		std::vector<std::unique_ptr<EditCommand>> m_pCommands{};
		size_t m_Count{}; // How many of them are done. Those after it are undone.
		bool m_IsStepOpen{};
	};
}
