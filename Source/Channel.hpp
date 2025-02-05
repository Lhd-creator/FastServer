#pragma once
#include <iostream>
#include <string>
#include <functional>
#include <unistd.h>
#include <stdint.h>
#include <sys/epoll.h>
/*这是一个Channel类，作用是负责对epoll事件进行管理*/
#define DEFAULT_FD -1
namespace Mudo
{
    //事件处理方法的类型
    using EventCallBack = std::function<void()>;
    class Channel
    {
    private:
        int _sockfd;
        // Channel需要监控的事件集合
        uint32_t _events;
        // 触发的事件集合
        uint32_t _revents;
        /*处理各类事件的回调函数*/
        //读事件处理
        EventCallBack _read_handler;
        //写事件处理
        EventCallBack _write_handler;
        //异常事件处理
        EventCallBack _exception_handler;
        //连接关闭时执行的回调方法
        EventCallBack _cloes_handler;
        //任意事件被触发后都调用的回调函数
        EventCallBack _event_handler;
    public:
        Channel(int sockfd = DEFAULT_FD) : _sockfd(sockfd)
        {}
        ~Channel()
        {}
        int SockFd()
        {
            return _sockfd;
        }
        uint32_t Events()
        {
            return _events;
        }
        //文件fd是否可读
        bool IsReadable()
        {
            return (_revents & EPOLLIN);
        }
        //文件fd是否可写
        bool IsWriteable()
        {
            return (_revents & EPOLLOUT);
        }
        //将内核返回的就绪事件填入Channel中管理
        void SetRevents(uint32_t revents)
        {
            _revents = revents;
        }
        //设置对描述符的读事件监控
        void SetReadEventMonitoring()
        {
            _events |= EPOLLIN;

            //TODO--添加到eventloop模块中;
        }
        //设置对描述符的写事件监控
        void SetWriteEventMonitoring()
        {
            _events |= EPOLLOUT;
             //TODO--添加到eventloop模块中;
        }
        //禁用描述符读事件监控
        void DisableReadEventMonitoring()
        {
            _events &= ~(EPOLLIN);
            //TODO--修改进epoll内核
        }
        //禁用描述符写事件监控
        void DisableWriteEventMonitoring()
        {
             _events &= ~(EPOLLOUT);
             //TODO--修改进epoll内核
        }
        //禁用描述符的所有事件监控
        void DisableAllEventMonitorin()
        {
            _events = 0;
            //TODO--修改进epoll内核
        }
        //移除对描述符的监控
        void RemoveFdMonitoring()
        {
            //TODO--在eventloop实现;
        }
        //设置读事件回调方法
        void SetReadEventHandleCallBack(const EventCallBack& read_cb)
        {
            _read_handler = read_cb;
        }
        //设置写事件回调方法
        void SetWriteEventHandleCallBack(const EventCallBack& write_cb)
        {
           _write_handler = write_cb;
        }
        //设置异常事件回调方法
        void SetExceptEventHandleCallBack(const EventCallBack& execpt_cb)
        {
            _exception_handler = execpt_cb;
        }
        //设置关闭连接回调方法
        void SetCloseHandleCallBack(const EventCallBack& close_cb)
        {
            _cloes_handler = close_cb;
        }
        //设置任意事件被触发后都调用的回调函数
        void SetEventHandleCallBack(const EventCallBack& event_cb)
        {
            _event_handler = event_cb;
        }
        //如果触发了事件，Channel只会调用这个函数
        void HandleEvents()
        {
            if((_revents & EPOLLIN) || (_revents & EPOLLRDHUP) || (_revents & EPOLLPRI))
            {
                //读事件就绪
                if(_read_handler) _read_handler();
                 //不管有没有事件触发，只要_event_handler不为空就执行
                if(_event_handler) _event_handler();
            }
            if(_revents & EPOLLOUT)
            {
                //写事件就绪
                if(_write_handler) _write_handler();
                 //不管有没有事件触发，只要_event_handler不为空就执行,用于刷新事件活跃度;
                if(_event_handler) _event_handler();
            }
            else if(_revents & EPOLLERR)
            {
                //异常事件
                if(_exception_handler) _exception_handler();
            }
            else if(_revents & EPOLLHUP)
            {
                //挂断事件
                if(_cloes_handler) _cloes_handler();
            }
            else {/*QAQ*/}
        }
    };
};