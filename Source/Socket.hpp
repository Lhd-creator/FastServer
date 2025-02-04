#pragma once
#include <iostream>
#include <string>
#include <cstring>
#include <ctime>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include "Log.hpp"
namespace Mudo
{
    static const int defaultBackQue = 8;
    static const int defaultFd = -1;
    class Socket
    {
    private:
        int _sockfd;
    public:
        Socket(int sockfd = defaultFd) : _sockfd(sockfd)
        {
        }
        ~Socket()
        {
        }
        // 创建套接字
        bool CreateSocket()
        {
            _sockfd = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            if (_sockfd < 0)
            {
                LOG(FATAL, "create sockfd failed!\n");
                return false;
            }
            LOG(DEBUG, "create sockfd success!\n");
            return true;
        }
        // bind地址信息
        bool BindSocket(uint16_t port)
        {
            struct sockaddr_in addr;
            addr.sin_family = AF_INET;
            addr.sin_port = ::htons(port);
            addr.sin_addr.s_addr = INADDR_ANY;
            if (::bind(_sockfd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
            {
                LOG(FATAL, "bind sockfd failed!\n");
                return false;
            }
            LOG(DEBUG, "bind sockfd success!\n");
            return true;
        }
        bool ListenSocket(int backqueue = defaultBackQue)
        {
            if (::listen(_sockfd, backqueue) < 0)
            {
                LOG(FATAL, "listen failed!\n");
                return false;
            }
            LOG(DEBUG, "listen success!\n");
            return true;
        }
        // accept
        int Accept()
        {
            struct sockaddr_in peer;
            socklen_t len = sizeof(peer);
            int fd = ::accept(_sockfd, (struct sockaddr *)&peer, &len);
            if (fd < 0)
            {
                LOG(WARNING, "get a new link falied!\n");
                return -1;
            }
            LOG(DEBUG,"get a new link,fd = %d\n",fd);
            return fd;
        }
        // 客户端连接server
        bool ConnectSocket(const std::string &serverip, uint16_t serverport) // 客户端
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
                LOG(ERROR, "client connection server failed!\n");
                return false;
            }
            return true;
        }
        ssize_t NoBlockRecv(void *buffer, size_t len)
        {
            return Recv(buffer, len, MSG_DONTWAIT);
        }
        ssize_t Recv(void *buffer, size_t len, int flag)
        {
            ssize_t n = ::recv(_sockfd, buffer, len, flag);
            return n;
        }
        ssize_t NoBlockSend(void *buffer, size_t len)
        {
            return Send(buffer, len, MSG_DONTWAIT);
        }
        ssize_t Send(const void *buffer, size_t len, int flag)
        {
            ssize_t n = ::send(_sockfd, buffer, len, flag);
            if (n < 0)
            {
                LOG(WARNING, "Send data failed!\n");
                return -1;
            }
            return n;
        }
        // 设置地址复用
        bool ReuseAddress()
        {
            int opt = 1;
            int n = ::setsockopt(_sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
            if (n < 0)
            {
                LOG(ERROR, "set SO_REUSEADDR failed!\n");
                return false;
            }
            LOG(DEBUG, "set SO_REUSEADDR success!\n");
            opt = 1;
            n = ::setsockopt(_sockfd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
            if (n < 0)
            {
                LOG(ERROR, "set SO_REUSEPORT failed!\n");
                return false;
            }
            LOG(DEBUG, "set SO_REUSEPORT success!\n");
            return true;
        }
        // 创建监听连接
        bool CreateServerConnect(uint16_t port,bool flag = false)
        {
            if (!CreateSocket())
                return false;
            //是否启用描述符非阻塞
            if(flag) SetNoBlock();
            if (!BindSocket(port))
                return false;
            if (!ListenSocket())
                return false;
            //启动地址复用
            ReuseAddress();
            return true;
        }
        // 创建客户端连接
        bool CreateClientConnect(const std::string& ip,uint16_t port)
        {
            if (!CreateSocket())
                return false;
            if (!ConnectSocket(ip,port))
                return false;
            LOG(DEBUG, "client connect success!\n");
            return true;
        }
        // 设置描述符非阻塞
        bool SetNoBlock()
        {
            int flag = ::fcntl(_sockfd,F_GETFL);
            if(flag < 0)
            {
                LOG(ERROR,"get fd status error!\n");
                return false;
            }
            int n = ::fcntl(_sockfd,F_SETFL,flag | O_NONBLOCK);
            if(n < 0)
            {
                LOG(ERROR,"set fd no block error!\n");
                return false;
            }
            LOG(DEBUG,"set fd no block success!\n");
            return true;
        }
        //关闭描述符
        void Close()
        {
            if(_sockfd > 0)
            {
                ::close(_sockfd);
            }
        }
        int Fd()
        {
            return _sockfd;
        }
    };
}