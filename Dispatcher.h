#pragma once

#include "Channel.h"
#include "EventLoop.h"
#include <string>
using namespace std;
class EventLoop;
class Dispatcher
{
public:

	Dispatcher(EventLoop* evloop);
	// 什么时候用虚析构函数呢？
	// 当涉及多态的时候用虚析构函数
	// 假设有一个父类和一个子类，父类指针指向了子类
	// 当父类调用虚函数，由于析构函数不是虚函数，指向的还是父类本身
	// 所以最后是析构了父类本身而非子类
	virtual ~Dispatcher();
	virtual int add() = 0;
	// 删除
	virtual int remove() = 0;
	// 修改
	virtual int modify() = 0;
	// 事件监测,判断多路复用上是否有事件被触发了，有的话像epoll再调用epoll_ctl的时候会有一个epoll_event类型的传出参数
	// 这个传出参数就相当于dispatcherData，所以要用evLoop
	virtual int dispatch(int timeout = 2) = 0; // 单位: s
	inline void setChannel(Channel* channel)
	{
		m_channel = channel;
	}

protected:
	string m_name = string();
	Channel* m_channel;
	EventLoop* m_evLoop;

};