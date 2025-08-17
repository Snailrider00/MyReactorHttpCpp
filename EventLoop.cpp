#include "EventLoop.h"
#include <assert.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "EpollDispatcher.h"
#include "PollDispatcher.h"
#include "SelectDispatcher.h"



// 委托构造函数
EventLoop::EventLoop():EventLoop(string())
{
}

EventLoop::EventLoop(const string threadName)
{
	m_isQuit = true; // 默认没有启动
	m_threadID = this_thread::get_id();
	m_threadName = threadName == string() ? "MainThread" : threadName;
	m_dispatcher = new EpollDispatcher(this);
	// map
	m_channelMap.clear();

	int ret = socketpair(AF_UNIX, SOCK_STREAM, 0,m_socketPair);
	if (ret == -1)
	{
		perror("socketpair");
		exit(0);
	}
#if 0
	// 制定规则：evLoop->socketpair[0]发送数据，evLoop->socketpair[1]接收数据
	Channel* channel = new Channel(m_socketPair[1], FDEvent::ReadEvent,
		readLocalMessage, NULL, NULL, this);
#else
	// 使用非静态函数指针
	// 绑定函数调用打包器,bind是和function配合使用的
	auto obj = bind(&EventLoop::readMessage, this);
	Channel* channel = new Channel(m_socketPair[1], FDEvent::ReadEvent,
		obj, NULL, NULL, this);
#endif

	// channel添加到任务队列
	addTask( channel, ElemType::ADD);
}

EventLoop::~EventLoop()
{
}


// 只有子线程才能调用，主线程不参与处理事件
// 主线程阻塞在accept(),而子线程阻塞在		dispatcher->dispatch(evLoop, 2);
int EventLoop::run()
{
	m_isQuit = false;
	// 比较线程是否正常
	if (m_threadID != this_thread::get_id())
	{
		return -1;
	}
	// 循环进行事件处理
	while (!m_isQuit)
	{
		// 子线程在这里阻塞
		m_dispatcher->dispatch();
		// 一旦不阻塞了，就开始处理任务
		processTaskQ();
	}
	return 0;
}



int EventLoop::eventActive(int fd, int event)
{
	if (fd < 0)
	{
		return -1;
	}
	// 去除channel,分装了fd和读写回调
	Channel* channel = m_channelMap[fd];
	assert(channel->getSocket() == fd);
	if (event & (int)FDEvent::ReadEvent && channel->readCallback)
	{
		channel->readCallback(const_cast<void*>(channel->getArg()));
	}
	if (event & (int)FDEvent::WriteEvent && channel->writeCallback)
	{
		channel->writeCallback(const_cast<void*>(channel->getArg()));
	}

	return 0;
}

int EventLoop::addTask(Channel * channel, ElemType type)
{
	// 加锁，保护共享资源
	m_mutex.lock();
	// 创建新的节点
	struct ChannelElement* node = new ChannelElement;
	node->channel = channel;
	node->type = type;
	m_taskQ.push(node);
	m_mutex.unlock();
	// 处理节点
		/*
	* 细节:
	*   1. 对于链表节点的添加: 可能是当前线程也可能是其他线程(主线程)
	*       1). 修改fd的事件, 当前子线程发起, 当前子线程处理
	*       2). 添加新的fd, 添加任务节点的操作是由主线程发起的
	*   2. 不能让主线程处理任务队列, 需要由当前的子线程取处理
	*/
	if (m_threadID == this_thread::get_id())
	{
		// 子线程视角，主线程在添加任务的时候，不是直接用自己的线程添加的
		// 而是创建一个子线程用子线程添加
		processTaskQ();
	}
	else
	{
		// 主线程 -- 告诉子线程去处理任务队列中的任务
		// 1. 子线程在工作，那没办法
		// 2. 子线程被阻塞了，当select/poll/epoll检测的集合中没有文件描述符被激活
		// 那么就会阻塞，如果此时刚好有客户端连接，主线程把这个任务写进了任务队列，却执行不了
		// 解决方法是让主线程和子线程能够实现通信，在初始化的时候定义一个管道
		// 这样还可以在dispatcher开始执行监听之前就调用epoll_ctl至少管理一个文件描述符
		taskWakeup();
	}
	return 0;
}

int EventLoop::processTaskQ()
{
	// 取出头结点
	while (!m_taskQ.empty())
	{
		m_mutex.lock();
		ChannelElement* node = m_taskQ.front();
		m_taskQ.pop();  // 删除节点
		m_mutex.unlock();
		Channel* channel = node->channel;
		if (node->type == ElemType::ADD)
		{
			// 添加
			add(channel);
		}
		else if (node->type == ElemType::DELETE)
		{
			// 删除
			remove(channel);
		}
		else if (node->type == ElemType::MODIFY)
		{
			// 修改
			modify(channel);
		}
		delete node;
	}
	return 0;
}

int EventLoop::add(Channel * channel)
{
	int fd = channel->getSocket();
	// 找到fd对应的数组元素位置, 并存储
	if (m_channelMap.find(fd) == m_channelMap.end())
	{
		m_channelMap.insert(make_pair(fd, channel));
		m_dispatcher->setChannel(channel);
		int ret = m_dispatcher->add();
		return ret;
	}
	return -1;
}

int EventLoop::remove(Channel * channel)
{
	int fd = channel->getSocket();
	if (m_channelMap.find(fd) == m_channelMap.end())
	{
		return -1;
	}
	m_dispatcher->setChannel(channel);
	int ret = m_dispatcher->remove();
	return ret;
}

int EventLoop::modify(Channel * channel)
{
	int fd = channel->getSocket();
	if (m_channelMap.find(fd) == m_channelMap.end())
	{
		return -1;
	}
	m_dispatcher->setChannel(channel);
	int ret = m_dispatcher->modify();
	return ret;
}

int EventLoop::freeChannel(Channel * channel)
{
	// 删除 channel 和 fd 的对应关系
	auto it = m_channelMap.find(channel->getSocket());
	if (it != m_channelMap.end())
	{
		m_channelMap.erase(it);
		close(channel->getSocket());
		delete channel;
	}
	return 0;
}


// 读本地数据，没什么意义，主要是当主线程添加了一个任务的时候
// 有可能子线程全部被阻塞了，他们的多路复用中没有文件描述符被激活
// 所以主线程主动喊一下子线程去处理任务
// 这是函数指针指向非静态成员的情况，要使用function指向非静态函数指针
int EventLoop::readMessage()
{
	char buf[256];
	read(m_socketPair[1], buf, sizeof(buf));
	return 0;
}

// 是上面非静态函数readMessage的静态函数版本
int EventLoop::readLocalMessage(void * arg)
{
	EventLoop* evloop = static_cast<EventLoop*>(arg);
	char buf[256];
	read(evloop->m_socketPair[1], buf, sizeof(buf));
	return 0;
}

void EventLoop::taskWakeup()
{
	const char* msg = "我是要成为海贼王的男人!!!";
	write(m_socketPair[0], msg, strlen(msg));
}
