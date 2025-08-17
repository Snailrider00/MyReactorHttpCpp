#pragma once

#include "Dispatcher.h"
#include <thread>
#include <queue>
#include <map>
#include <mutex>
#include <string>
using namespace std;

// 处理该节点中的channel方式
enum class ElemType:char{ADD,DELETE,MODIFY};
// 定义任务队列节点
struct ChannelElement
{
	ElemType type; // 如何处理该节点的channel
	Channel* channel;
};
class Dispatcher;
class EventLoop
{
public:
	// 初始化
	EventLoop();
	EventLoop(const string threadName);
	~EventLoop();

	// 运行EventLoop
	int run();	// 调用读写操作
	int eventActive(int fd, int event);

	// 任务队列添加任务
	int addTask(struct Channel* channel, ElemType type);
	// 处理任务到任务队列
	int processTaskQ();

	// 处理dispatcher中的节点
	int add(Channel* channel);
	int remove(Channel* channel);
	int modify(Channel* channel);
	// 释放channel
	int freeChannel(Channel* channel);
	int readMessage();
	static int readLocalMessage(void* arg);

	// 返回线程ID
	inline thread::id getThreadID()
	{
		return m_threadID;
	}
	inline string getThreadName()
	{
		return m_threadName;
	}
private:
	void taskWakeup();
private:
	bool m_isQuit;
	Dispatcher* m_dispatcher; // 封装了dispatcher，用于调用他的方法

	// 任务队列
	queue<ChannelElement*> m_taskQ;

	// map
	map<int, Channel*> m_channelMap;
	// 线程的id,name,mutex
	thread::id m_threadID;
	string m_threadName;
	mutex m_mutex;
	int m_socketPair[2]; // 存储本地通信的fd,通过socketpair初始化
};

