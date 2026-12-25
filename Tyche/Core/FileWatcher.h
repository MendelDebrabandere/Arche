#pragma once
#include <filesystem>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace tyche
{
	/**
	 * Notices when someone saves a file in a folder, so that the game can show the change while it is running.
	 */
	class FileWatcher final
	{
	public:
		explicit FileWatcher(const std::string& folder);

		// Ask this every frame. It has every file that was saved since the last time, seen from the folder, such as
		// "Places/Street.txt". It only looks now and then, and waits until nothing is being written anymore.
		std::vector<std::string> GetChanges(float deltaTime);

	private:
		using Times = std::unordered_map<std::filesystem::path::string_type, std::filesystem::file_time_type>;
		Times ReadTimes() const;

		std::filesystem::path m_Folder{};
		Times m_Times{};
		std::set<std::string> m_Changes{};
		float m_TimeLeft{};
	};
}
