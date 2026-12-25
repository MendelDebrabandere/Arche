#include "Tyche/Core/TaskThread.h"

using namespace tyche;

TaskThread::TaskThread()
{
	m_Thread = std::thread{ &TaskThread::Run, this };
}

TaskThread::~TaskThread()
{
	Stop();
}

void TaskThread::Add(Task task)
{
	{
		const std::lock_guard lock{ m_Mutex };
		m_Tasks.push(std::move(task));
	}
	m_HasChanged.notify_one();
}

void TaskThread::Stop()
{
	{
		const std::lock_guard lock{ m_Mutex };
		m_IsQuitting = true;
	}
	m_HasChanged.notify_one();
	if (m_Thread.joinable())
		m_Thread.join();
}

void TaskThread::Run()
{
	while (true)
	{
		std::unique_lock lock{ m_Mutex };
		m_HasChanged.wait(lock, [this] { return m_IsQuitting || !m_Tasks.empty(); });
		if (m_IsQuitting) return;

		const Task task{ std::move(m_Tasks.front()) };
		m_Tasks.pop();
		lock.unlock();

		task();
	}
}
