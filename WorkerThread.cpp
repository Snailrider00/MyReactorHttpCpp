#include "WorkerThread.h"
#include "EventLoop.h"
#include <stdio.h>

void WorkerThread::running()
{
	// 子线程的evLoop是个共享资源，主线程也可能拿，所以要锁一下
	m_mutex.lock();
	m_evLoop = new EventLoop(m_name);
	m_mutex.unlock();
	// 解开条件变量
	m_cond.notify_one();
	m_evLoop->run();
}

WorkerThread::WorkerThread(int index)
{
	m_evLoop = nullptr;
	m_thread = nullptr;
	m_threadID = this_thread::get_id();
	m_name= "SubThread-%d"+to_string(index);
}

WorkerThread::~WorkerThread()
{
	if (m_evLoop != nullptr)
	{
		delete m_evLoop;
	}
}

void WorkerThread::run()
{
	// 创建子线程,第一个参数是一个函数，执行这个函数的业务逻辑，第二个参数是要给第一个参数中函数的参数
	m_thread = new thread(&WorkerThread::running, this);
	// 工作流程是这样的
	// 主线程找到子线程，拿出子线程的eventLoop,然后给这个eventLoop的任务队列添加一个任务
	// 之后子线程就去执行任务队列中的任务
	// 可是多线程就是不知道什么时候子线程能把eventLoop创建好，所以下面要用条件变量阻塞一下主线程
	

	// 阻塞主线程,unique_lock是一个模板类传给它一个mutex，它会自动管理
	// 无需手动解锁，创建之后自动上锁，函数结束自动解锁
	// 这里一定要封装是因为条件变量的wait要传入一个unique_lock类型的参数
	unique_lock<mutex> locker(m_mutex);
	// 检测子线程中的enLoop有没有创建好，没创建好就阻塞
	while (m_evLoop == nullptr)
	{
		m_cond.wait(locker);
	}
}
