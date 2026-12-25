#pragma once
#include <functional>
#include <optional>
#include <string>

#include "Editor/EditHistory.h"
#include "Editor/SceneText.h"

/**
 * Everything that someone can do to a scene.
 */
namespace tyche
{
	// Changes both the text and the object that is on the screen
	class ChangeValueCommand final : public EditCommand
	{
	public:
		using Apply = std::function<void(const PropertyPath& path, const std::string& value)>;

		ChangeValueCommand(SceneText& text, const PropertyPath& path, const std::string& before, const std::string& after, const Apply& apply);

		void Do() override;
		void Undo() override;
		bool Merge(const EditCommand& next) override;
		bool ChangesNothing() const override { return m_Before == m_After; }
		const std::filesystem::path& GetFile() const override { return m_Path.Object.File; }

	private:
		SceneText& m_Text;
		PropertyPath m_Path{};
		std::string m_Before{};
		std::string m_After{};
		std::optional<std::string> m_TextBefore{}; // Empty when the file didn't mention it, because it had its normal value
		Apply m_Apply{};
	};

	// Only changes the text, so the scene has to be opened again. Deleting is the same as adding, but the other way around.
	class AddObjectCommand final : public EditCommand
	{
	public:
		enum class Kind { Add, Delete };

		AddObjectCommand(SceneText& text, const std::filesystem::path& file, const SceneText::Block& block, Kind kind, const std::function<void()>& reopen);

		void Do() override { Change(m_Kind == Kind::Add); }
		void Undo() override { Change(m_Kind == Kind::Delete); }
		const std::filesystem::path& GetFile() const override { return m_File; }

	private:
		void Change(bool isAdding);

		SceneText& m_Text;
		std::filesystem::path m_File{};
		SceneText::Block m_Block{};
		Kind m_Kind{};
		std::function<void()> m_Reopen{};
	};
}
