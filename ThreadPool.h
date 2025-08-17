#pragma once
#include "EventLoop.h"
#include "WorkerThread.h"
#include <vector>
// 定义线程池
class ThreadPool
{
public:
	// 初始化线程池
	ThreadPool (EventLoop* mainLoop, int count);
	~ThreadPool();
	// 启动线程池
	void run();

	// 取出线程池中的某个子线程的反应堆实例
	EventLoop* takeWorkerEventLoop();
private:
	// 主线程的反应堆模型,主要是当threadNum为0的时候，线程池启动不了
	// 没有线程处理任务，就由主线程处理，变成了一个单反应堆模型
	EventLoop* m_mainLoop;
	bool m_isStart;
	int m_threadNum;
	vector<WorkerThread*> m_workerThreads;
	int m_index;
};

