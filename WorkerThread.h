#pragma once
#include <thread>
#include "EventLoop.h"
#include <string>
#include <mutex>
#include <condition_variable>
// 定义子线程的结构体
class WorkerThread
{
private:
	thread* m_thread;
	thread::id m_threadID; // ID
	string m_name;
	mutex m_mutex;
	condition_variable m_cond;
	EventLoop* m_evLoop;
private:
	void running();
public:
	// 初始化
	WorkerThread(int index);
	~WorkerThread();

	// 启动线程
	void run();
	inline EventLoop* getEventLoop()
	{
		return m_evLoop;
	}
};

