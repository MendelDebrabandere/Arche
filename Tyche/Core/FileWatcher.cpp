#include "Tyche/Core/FileWatcher.h"

using namespace tyche;

FileWatcher::FileWatcher(const std::string& folder)
	: m_Folder{ folder }
	, m_Times{ ReadTimes() }
{
}

std::vector<std::string> FileWatcher::GetChanges(float deltaTime)
{
	m_TimeLeft -= deltaTime;
	if (m_TimeLeft > 0.f) return {};

	constexpr float interval{ 0.5f };
	m_TimeLeft = interval;

	bool isStillChanging{};
	const Times times{ ReadTimes() };
	for (const auto& [file, time] : times)
	{
		const auto it{ m_Times.find(file) };
		if (it != m_Times.end() && it->second == time) continue;

		m_Changes.insert(std::filesystem::path{ file }.lexically_relative(m_Folder).generic_string());
		isStillChanging = true;
	}
	m_Times = times;
	if (isStillChanging) return {};

	const std::vector<std::string> changes{ m_Changes.begin(), m_Changes.end() };
	m_Changes.clear();
	return changes;
}

FileWatcher::Times FileWatcher::ReadTimes() const
{
	// A file can disappear while this looks at it, and that isn't an error
	std::error_code error{};
	Times times{};
	for (const auto& entry : std::filesystem::recursive_directory_iterator{ m_Folder, error })
	{
		if (entry.is_regular_file(error))
			times[entry.path().native()] = entry.last_write_time(error);
	}
	return times;
}
