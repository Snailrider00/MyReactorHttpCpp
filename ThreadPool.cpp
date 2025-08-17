#include "ThreadPool.h"
#include <stdlib.h>
#include <assert.h>




ThreadPool::ThreadPool(EventLoop * mainLoop, int count)
{
	m_index = 0;
	m_isStart = false;
	m_mainLoop = mainLoop;
	m_threadNum = count;
	m_workerThreads.clear();
}

ThreadPool::~ThreadPool()
{
	for (auto item : m_workerThreads)
	{
		delete item;
	}
}

void ThreadPool::run()
{
	// 一定保证pool存在且为开状态
	assert(!m_isStart);
	// 保险措施，保证是主线程
	if (m_mainLoop->getThreadID() != this_thread::get_id())
	{
		exit(0);
	}
	m_isStart = true;
	if (m_threadNum>0)
	{
		for (int i = 0; i < m_threadNum; ++i)
		{
			// 初始化一个workerThread类，注意我们还没有创建这个线程
			WorkerThread* subThread = new WorkerThread(i);
			subThread->run();
			// 这一步才调用了pthread_create，这个函数也就主线程会运行一次，所以这哩被创建出的线程不会重复创建
			m_workerThreads.push_back(subThread);
		}
	}
}

EventLoop * ThreadPool::takeWorkerEventLoop()
{
	assert(m_isStart);
	if (m_mainLoop->getThreadID() != this_thread::get_id())
	{
		exit(0);
	}
	// 从线程池中找一个子线程，然后取出里面的反应堆实例
	EventLoop* evLoop = m_mainLoop;
	if (m_threadNum > 0)
	{
		evLoop = m_workerThreads[m_index]->getEventLoop();
		m_index = ++m_index % m_threadNum;
	}
	return evLoop;
}
