#pragma once
#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>

namespace arche
{
	// Carries out tasks on its own thread, one after the other
	class TaskThread final
	{
	public:
		using Task = std::function<void()>;

		TaskThread();
		~TaskThread();
		TaskThread(const TaskThread&) = delete;
		TaskThread(TaskThread&&) = delete;
		TaskThread& operator=(const TaskThread&) = delete;
		TaskThread& operator=(TaskThread&&) = delete;

		void Add(Task task);
		// Waits for the current task. The ones after it don't happen anymore, also when they are added later.
		void Stop();

	private:
		void Run();

		std::queue<Task> m_Tasks{};
		std::mutex m_Mutex{};
		std::condition_variable m_HasChanged{};
		bool m_IsQuitting{};
		std::thread m_Thread{};
	};
}
