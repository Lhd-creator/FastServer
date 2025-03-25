#pragma once
#include <iostream>
#include <string>
#include <cstdio>
#include <memory>
#include <functional>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#include <fcntl.h>
#include <string.h>
#include <signal.h>
#include "Log.hpp"
#define MAX_LISTEN_BACKLOG 1024

class TcpSocket
{
private:
    bool CreateSocket()
    {
        _sockfd = ::socket(AF_INET, SOCK_STREAM, 0);
        if (_sockfd < 0)
        {
            LOG(FATAL, "Create socket error!\n");
            return false;
        }
        LOG(DEBUG, "create sock done!,sockfd = %d\n", _sockfd);
        return true;
    }
    // 设置描述符非阻塞
    void SetFdNoBlock(int fd)
    {
        // 先获取描述符状态
        int flag = ::fcntl(fd, F_GETFL);
        // 设置非阻塞
        ::fcntl(fd, F_SETFL, flag | O_NONBLOCK);
    }
    bool BindSocket(uint16_t port)
    {
        struct sockaddr_in peer;
        memset(&peer, 0, sizeof(peer));
        peer.sin_family = AF_INET;
        peer.sin_addr.s_addr = INADDR_ANY;
        peer.sin_port = ::htons(port);
        if (::bind(_sockfd, (struct sockaddr *)&peer, sizeof(peer)) < 0)
        {
            LOG(FATAL, "bind error!\n");
            return false;
        }
        LOG(DEBUG, "bind success!\n");
        return true;
    }
    // ip地址复用
    void RetryAddress()
    {
        int opt = 1;
        ::setsockopt(_sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof opt);
        opt = 1;
        ::setsockopt(_sockfd, SOL_SOCKET, SO_REUSEPORT, (void *)&opt,sizeof(int));
    }
    bool ListenSocket(int block = MAX_LISTEN_BACKLOG)
    {
        // 监听连接请求
        if (::listen(_sockfd, block) < 0)
        {
            LOG(FATAL, "listen error!\n");
            return false;
        }
        LOG(DEBUG, "listen succss!\n");
        return true;
    }

public:
    TcpSocket() {}
    TcpSocket(int sockfd) : _sockfd(sockfd)
    {
    }
    ~TcpSocket()
    {
        if (_sockfd > 0)
        {
            ::close(_sockfd);
        }
    }
    int SockFd()
    {
        return _sockfd;
    }
    int AcceptSocket()
    {
        // 不关心client具体ip
        int sockfd = ::accept(_sockfd, nullptr, nullptr);
        if (sockfd < 0)
        {
            LOG(ERROR, "获取新连接异常!\n");
            return -1;
        }
        SetFdNoBlock(sockfd);
        return sockfd;
    }
    bool Connect(const std::string &serverip, uint16_t serverport) // 客户端
    {
        struct sockaddr_in server; // 发送给谁？？ server！！
        memset(&server, 0, sizeof(server));
        // 填充servrip && port
        server.sin_family = AF_INET;
        // server.sin_addr.s_addr = inet_addr(serverip.c_str());
        ::inet_pton(AF_INET, serverip.c_str(), &server.sin_addr);
        server.sin_port = htons(serverport);
        int n = ::connect(_sockfd, (struct sockaddr *)&server, sizeof(server));
        if (n < 0)
        {
            return false;
        }
        return true;
    }
    void Close()
    {
        if (_sockfd > 0)
        {
            ::close(_sockfd);
        }
    }
    bool CreateServer(uint16_t port, int backlog = MAX_LISTEN_BACKLOG, bool block_enable = false)
    {
        if (!CreateSocket())
        {
            return false;
        }
        if (block_enable)
        {
            SetFdNoBlock(_sockfd);
        }
        if (!BindSocket(port))
        {
            return false;
        }
        if (!ListenSocket(backlog))
        {
            return false;
        }
        // 设置ip地址复用
        RetryAddress();
        LOG(DEBUG, "Tcp套接字初始化完毕!\n");
        return true;
    }
    bool CreateClient(uint16_t port, const std::string &ip)
    {
        // 1. 创建套接字，2.指向连接服务器
        if (!CreateSocket())
            return false;
        if (!Connect(ip, port))
            return false;
        LOG(DEBUG, "初始化客户端套接字完毕!\n");
        return true;
    }
    ssize_t Send(const void *in, size_t len)
    {
        ssize_t n = ::send(_sockfd, in, len, 0);
        if (n < 0)
        {
            if (errno == EINTR || errno == EAGAIN) return 0;
            LOG(ERROR, "本次发送数据操作异常!,n = %d\n",n);
            return -1;
        }
        LOG(DEBUG, "发送数据完毕,发送字节:%d\n", n);
        return n;
    }
    ssize_t Recv(void *in, size_t len)
    {
        errno = 0;
        ssize_t n = ::recv(_sockfd, in, len, 0);
        if (n <= 0)
        {
            if (errno == EINTR || errno == EAGAIN)
                return 0;
            LOG(ERROR, "本次接收数据操作异常!,n = %d\n", n);
            return -1;
        }
        LOG(DEBUG, "接收数据完毕,接收字节:%d\n", n);
        return n;
    }

private:
    int _sockfd;
};

class NetWork
{
public:
    NetWork()
    {
        signal(SIGPIPE, SIG_IGN);
    }
};
static NetWork work;