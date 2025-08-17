#pragma once
#include<functional>
//typedef int(*handleFunc)(void* arg);
// 这个函数指针只能指向 普通函数 或者是 静态成员函数
// 原因很简单，普通函数是直接存在的，静态成员函数属于类而非对象实例
// 而普通成员函数属于实例，它在内存是不存在的，只有实例创建后才存在，自然不能指向其地址
// 如果我们想用一个函数指针指向普通类成员函数，就要用cpp11新特性function
//using handleFunc = int(*)(void*);

// 定义文件描述符的读写时间
enum class FDEvent
{
	TimeOut = 0x01,
	ReadEvent = 0x02,
	WriteEvent = 0x04
};

class Channel
{
public:
	// function就是可调用对象包装器。可调用对象包装器打包的是：1. 函数指针  2. 可调用对象（可以像函数一样使用，如仿函数）
	// 最终的到一个地址（指针），但是不去调用，handleFunc实际上最后得到了一个int(*)(void*)函数指针。
	using handleFunc = std::function<int(void*)>;
	Channel(int fd, FDEvent events, handleFunc readFunc, handleFunc writeFunc, handleFunc destroyFunc, void* arg);
	// 回调函数
	handleFunc readCallback;
	handleFunc writeCallback;
	handleFunc destroyCallback;

	// 修改fd的写时间(要么检测，要么不检测)，读事件不用改，是一定要检测的
	void writeEventEnable(bool flag);
	// 判断是否需要检测文件描述符的写事件
	bool isWriteEventEnable();
	// 取出私有成员变量
	inline int getEvent()
	{
		return m_events;
	}
	inline int getSocket()
	{
		return m_fd;
	}
	inline const void* getArg()
	{
		return m_arg;
	}
private:

	int m_fd;
	int m_events;
	void * m_arg;
};
