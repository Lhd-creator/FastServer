#pragma once
#include <mutex>
#include <iostream>
#include <string>
#include <ctime>
#include <memory>
#include <unordered_map>
#include <cstdio>
#include <fstream>
#include <functional>
#include <cstdarg>
#include <cstdint>
#include <vector>
#include <cassert>
#include <cstring>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <cstdlib>
#include <sys/epoll.h>
// 日志等级
#define INFO 0
#define DEBUG 1
#define WARNING 2
#define ERROR 3
#define FATAL 4
// 打印方式
#define LOGTOSCREEN 5
#define LOGTOFILE 6

// 缓冲区大小
#define SIZE 1024
#define TIMTSIZE 512
struct LogData
{
    std::string _loglevel;    // 日志等级
    std::string _curfilename; // 当前文件名
    int _line;                // 行号
    std::string _curlogtime;  // 当前日志信息出现的时间
    std::string _loginfo;     // 日志信息
};
class Log
{
private:
    int _type;
    std::string _logfile;
    std::mutex _mtx;
    bool _flag = false;

private:
    std::string GetCurTime()
    {
        char timeBuffer[TIMTSIZE];
        // 获取当前系统时间
        time_t nowtime = time(nullptr);
        // 转换成年月日
        struct tm *timePtr = localtime(&nowtime);
        snprintf(timeBuffer, sizeof(timeBuffer), "%d-%02d-%02d %02d:%02d:%02d",
                 timePtr->tm_year + 1900,
                 timePtr->tm_mon + 1,
                 timePtr->tm_mday,
                 timePtr->tm_hour,
                 timePtr->tm_min,
                 timePtr->tm_sec);
        return timeBuffer;
    }
    void LogMsgToScreen(const LogData &loginfo)
    {
        printf("[%s][%s][%d][%s] %s",
               loginfo._loglevel.c_str(),
               loginfo._curfilename.c_str(),
               loginfo._line, loginfo._curlogtime.c_str(),
               loginfo._loginfo.c_str());
    }
    void LogMsgToFile(const LogData &loginfo)
    {
        char outbuffer[SIZE];
        // 格式化填充进buffer中
        snprintf(outbuffer, sizeof(outbuffer), "[%s][%s][%d][%s] %s",
                 loginfo._loglevel.c_str(),
                 loginfo._curfilename.c_str(),
                 loginfo._line,
                 loginfo._curlogtime.c_str(),
                 loginfo._loginfo.c_str());
        std::ofstream ofs(_logfile, std::ios::app | std::ios::out | std::ios::binary);
        if (!ofs.is_open())
            return;
        ofs.write(outbuffer, sizeof(outbuffer));
        ofs.close();
    }
    void FlushLogMsg(const LogData &loginfo)
    {
        std::lock_guard<std::mutex> Lock(_mtx);
        switch (_type)
        {
        case LOGTOSCREEN:
            LogMsgToScreen(loginfo);
            break;
        case LOGTOFILE:
            LogMsgToFile(loginfo);
            break;
        }
    }
    std::string LevelToString(int level)
    {
        switch (level)
        {
        case DEBUG:
            return "DEBUG";
            break;
        case INFO:
            return "INFO";
            break;
        case WARNING:
            return "WARNING";
            break;
        case ERROR:
            return "ERROR";
            break;
        case FATAL:
            return "FATAL";
            break;
        default:
            return "UNKNOW";
            break;
        }
    }

public:
    Log(const std::string logfile = "./log.txt") : _logfile(logfile), _type(LOGTOSCREEN)
    {
    }
    ~Log()
    {
    }
    void ModifyType(int type)
    {
        _type = type;
    }
    // 是否过滤DEBUG级别日志信息--flag
    void LogMessage(int level, std::string filename, int filenumber, const char *format, ...)
    {
        if (level == DEBUG && _flag)
            return;
        LogData info;
        info._loglevel = LevelToString(level);
        info._curfilename = filename;
        info._line = filenumber;
        info._curlogtime = GetCurTime();
        va_list st;
        va_start(st, format);
        char infoBuffer[SIZE];
        vsnprintf(infoBuffer, sizeof(infoBuffer), format, st);
        info._loginfo = infoBuffer;
        FlushLogMsg(info);
    }
    void IsOpenFiltration(int flag)
    {
        _flag = flag;
    }
};
Log lg;
#define LOG(_LEVEL_, format, ...)                                          \
    do                                                                     \
    {                                                                      \
        lg.LogMessage(_LEVEL_, __FILE__, __LINE__, format, ##__VA_ARGS__); \
    } while (0)
#define MODLOGTYPE(type, _LEVEL_, format, ...)                             \
    do                                                                     \
    {                                                                      \
        lg.ModifyType(type);                                               \
        lg.LogMessage(_LEVEL_, __FILE__, __LINE__, format, ##__VA_ARGS__); \
    } while (0)
// 启用过滤
#define OPEN_FILTRATION_DEBUG()    \
    do                             \
    {                              \
        lg.IsOpenFiltration(true); \
    } while (0)
// 关闭过滤
#define CLOSE_FILTRATION_DEBUG()    \
    do                              \
    {                               \
        lg.IsOpenFiltration(false); \
    } while (0)


#define BUFFER_DEFAULT_SIZE 1024
class Buffer
{
private:
    std::vector<char> _buffer; // 使用vector进行内存空间管理
    uint64_t _reader_idx;      // 读偏移
    uint64_t _writer_idx;      // 写偏移
public:
    Buffer() : _reader_idx(0), _writer_idx(0), _buffer(BUFFER_DEFAULT_SIZE) {}
    char *Begin()
    {
        return &*_buffer.begin();
    }
    // 获取当前写入起始地址, _buffer的空间起始地址，加上写偏移量
    char *WritePosition()
    {
        return Begin() + _writer_idx;
    }
    // 获取当前读取起始地址
    char *ReadPosition()
    {
        return Begin() + _reader_idx;
    }
    // 获取缓冲区末尾空闲空间大小--写偏移之后的空闲空间, 总体空间大小减去写偏移
    uint64_t TailIdleSize()
    {
        return _buffer.size() - _writer_idx;
    }
    // 获取缓冲区起始空闲空间大小--读偏移之前的空闲空间
    uint64_t HeadIdleSize()
    {
        return _reader_idx;
    }
    // 获取可读数据大小 = 写偏移 - 读偏移
    uint64_t ReadAbleSize()
    {
        return _writer_idx - _reader_idx;
    }
    // 将读偏移向后移动
    void MoveReadOffset(uint64_t len)
    {
        if (len == 0)
            return;
        // 向后移动的大小，必须小于可读数据大小
        assert(len <= ReadAbleSize());
        _reader_idx += len;
    }
    // 将写偏移向后移动
    void MoveWriteOffset(uint64_t len)
    {
        // 向后移动的大小，必须小于当前后边的空闲空间大小
        assert(len <= TailIdleSize());
        _writer_idx += len;
    }
    // 确保可写空间足够（整体空闲空间够了就移动数据，否则就扩容）
    void EnsureWriteSpace(uint64_t len)
    {
        // 如果末尾空闲空间大小足够，直接返回
        if (TailIdleSize() >= len)
        {
            LOG(DEBUG, "buffer has space!\n");
            return;
        }
        // 末尾空闲空间不够，则判断加上起始位置的空闲空间大小是否足够, 够了就将数据移动到起始位置
        if (len <= TailIdleSize() + HeadIdleSize())
        {
            // 将数据移动到起始位置
            uint64_t rsz = ReadAbleSize();                            // 把当前数据大小先保存起来
            std::copy(ReadPosition(), ReadPosition() + rsz, Begin()); // 把可读数据拷贝到起始位置
            _reader_idx = 0;                                          // 将读偏移归0
            _writer_idx = rsz;                                        // 将写位置置为可读数据大小， 因为当前的可读数据大小就是写偏移量
        }
        else
        {
            // 总体空间不够，则需要扩容，不移动数据，直接给写偏移之后扩容足够空间即可
            _buffer.resize(_writer_idx + len);
        }
    }
    // 写入数据
    void Write(const void *data, uint64_t len)
    {
        // 1. 保证有足够空间，2. 拷贝数据进去
        if (len == 0)
            return;
        EnsureWriteSpace(len);
        const char *d = (const char *)data;
        std::copy(d, d + len, WritePosition());
    }
    void WriteAndPush(const void *data, uint64_t len)
    {
        Write(data, len);
        MoveWriteOffset(len);
    }
    void WriteString(const std::string &data)
    {
        return Write(data.c_str(), data.size());
    }
    void WriteStringAndPush(const std::string &data)
    {
        WriteString(data);
        MoveWriteOffset(data.size());
    }
    void WriteBuffer(Buffer &data)
    {
        return Write(data.ReadPosition(), data.ReadAbleSize());
    }
    void WriteBufferAndPush(Buffer &data)
    {
        WriteBuffer(data);
        MoveWriteOffset(data.ReadAbleSize());
    }
    // 读取数据
    void Read(void *buf, uint64_t len)
    {
        // 要求要获取的数据大小必须小于可读数据大小
        assert(len <= ReadAbleSize());
        std::copy(ReadPosition(), ReadPosition() + len, (char *)buf);
    }
    void ReadAndPop(void *buf, uint64_t len)
    {
        Read(buf, len);
        MoveReadOffset(len);
    }
    std::string ReadAsString(uint64_t len)
    {
        // 要求要获取的数据大小必须小于可读数据大小
        assert(len <= ReadAbleSize());
        std::string str;
        str.resize(len);
        Read(&str[0], len);
        return str;
    }
    std::string ReadAsStringAndPop(uint64_t len)
    {
        assert(len <= ReadAbleSize());
        std::string str = ReadAsString(len);
        MoveReadOffset(len);
        return str;
    }
    char *FindCRLF()
    {
        char *res = (char *)memchr(ReadPosition(), '\n', ReadAbleSize());
        return res;
    }
    /*通常获取一行数据，这种情况针对是*/
    std::string GetLine()
    {
        char *pos = FindCRLF();
        if (pos == NULL)
        {
            return "";
        }
        // +1是为了把换行字符也取出来。
        return ReadAsString(pos - ReadPosition() + 1);
    }
    std::string GetLineAndPop()
    {
        std::string str = GetLine();
        MoveReadOffset(str.size());
        return str;
    }
    // 清空缓冲区
    void Clear()
    {
        // 只需要将偏移量归0即可
        _reader_idx = 0;
        _writer_idx = 0;
    }
};

static const int defaultBackQue = 8;
static const int defaultFd = -1;
// 封装的Tcp_Socket--可考虑使用模板方法模式封装udp_socket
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
        LOG(DEBUG, "get a new link,fd = %d\n", fd);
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
    ssize_t Recv(void *buffer, size_t len, int flag = 0)
    {
        ssize_t n = ::recv(_sockfd, buffer, len, flag);
        // 由外部判断是否接收数据成功
        return n;
    }
    ssize_t NoBlockSend(void *buffer, size_t len)
    {
        return Send(buffer, len, MSG_DONTWAIT);
    }
    ssize_t Send(const void *buffer, size_t len, int flag = 0)
    {
        ssize_t n = ::send(_sockfd, buffer, len, flag);
        // 由外部判断是否发送成功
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
    bool CreateServerConnect(uint16_t port, bool flag = false)
    {
        if (!CreateSocket())
            return false;
        // 是否启用描述符非阻塞
        if (flag)
            SetNoBlock();
        if (!BindSocket(port))
            return false;
        if (!ListenSocket())
            return false;
        // 启动地址复用
        ReuseAddress();
        return true;
    }
    // 创建客户端连接
    bool CreateClientConnect(const std::string &ip, uint16_t port)
    {
        if (!CreateSocket())
            return false;
        if (!ConnectSocket(ip, port))
            return false;
        LOG(DEBUG, "client connect success!\n");
        return true;
    }
    // 设置描述符非阻塞
    bool SetNoBlock()
    {
        int flag = ::fcntl(_sockfd, F_GETFL);
        if (flag < 0)
        {
            LOG(ERROR, "get fd status error!\n");
            return false;
        }
        int n = ::fcntl(_sockfd, F_SETFL, flag | O_NONBLOCK);
        if (n < 0)
        {
            LOG(ERROR, "set fd no block error!\n");
            return false;
        }
        LOG(DEBUG, "set fd no block success!\n");
        return true;
    }
    // 关闭描述符
    void Close()
    {
        if (_sockfd > 0)
        {
            ::close(_sockfd);
        }
    }
    int Fd()
    {
        return _sockfd;
    }
};
class Epoller;
#define DEFAULT_FD -1
// 事件处理方法的类型
using EventCallBack = std::function<void()>;
class Channel
{
private:
    int _sockfd;
    // Channel需要监控的事件集合
    uint32_t _events;
    // 触发的事件集合
    uint32_t _revents;
    // epoller指针
    Epoller* _poller;
    /*处理各类事件的回调函数*/
    // 读事件处理
    EventCallBack _read_handler;
    // 写事件处理
    EventCallBack _write_handler;
    // 异常事件处理
    EventCallBack _exception_handler;
    // 连接关闭时执行的回调方法
    EventCallBack _close_handler;
    // 任意事件被触发后都调用的回调函数
    EventCallBack _event_handler;

public:
    Channel(Epoller* epoll,int sockfd = DEFAULT_FD) : _sockfd(sockfd), _poller(epoll), _events(0), _revents(0)
    {
    }
    ~Channel()
    {
    }
    int SockFd()
    {
        return _sockfd;
    }
    uint32_t Events()
    {
        return _events;
    }
    // 文件fd是否可读
    bool IsReadable()
    {
        return (_revents & EPOLLIN);
    }
    // 文件fd是否可写
    bool IsWriteable()
    {
        return (_revents & EPOLLOUT);
    }
    // 将内核返回的就绪事件填入Channel中管理
    void SetRevents(uint32_t revents)
    {
        _revents = revents;
    }
    void Remove();
    void Modify();
    // 设置对描述符的读事件监控
    void SetReadEventMonitoring()
    {
        _events |= EPOLLIN;
        Modify();
    }
    // 设置对描述符的写事件监控
    void SetWriteEventMonitoring()
    {
        _events |= EPOLLOUT;
        Modify();
    }
    // 禁用描述符读事件监控
    void DisableReadEventMonitoring()
    {
        _events &= ~(EPOLLIN);
        Modify();
    }
    // 禁用描述符写事件监控
    void DisableWriteEventMonitoring()
    {
        _events &= ~(EPOLLOUT);
        // 修改进epoll内核
        Modify();
    }
    // 禁用描述符的所有事件监控
    void DisableAllEventMonitorin()
    {
        _events = 0;
        // 修改进epoll内核
        Modify();
    }
    // 移除对描述符的监控
    void RemoveFdMonitoring()
    {
        _events = 0;
        _revents = 0;
        Remove();
    }

    // 设置读事件回调方法
    void SetReadEventHandleCallBack(const EventCallBack &read_cb)
    {
        _read_handler = read_cb;
    }
    // 设置写事件回调方法
    void SetWriteEventHandleCallBack(const EventCallBack &write_cb)
    {
        _write_handler = write_cb;
    }
    // 设置异常事件回调方法
    void SetExceptEventHandleCallBack(const EventCallBack &execpt_cb)
    {
        _exception_handler = execpt_cb;
    }
    // 设置关闭连接回调方法
    void SetCloseHandleCallBack(const EventCallBack &close_cb)
    {
        _close_handler = close_cb;
    }
    // 设置任意事件被触发后都调用的回调函数
    void SetEventHandleCallBack(const EventCallBack &event_cb)
    {
        _event_handler = event_cb;
    }
    // 如果触发了事件，Channel只会调用这个函数
    void HandleEvents()
    {
        if ((_revents & EPOLLIN) || (_revents & EPOLLRDHUP) || (_revents & EPOLLPRI))
        {
            // 读事件就绪
            if (_read_handler)
                _read_handler();
            // 不管有没有事件触发，只要_event_handler不为空就执行
            if (_event_handler)
                _event_handler();
        }
        if (_revents & EPOLLOUT)
        {
            // 写事件就绪
            if (_write_handler)
                _write_handler();
            // 不管有没有事件触发，只要_event_handler不为空就执行,用于刷新事件活跃度;
            if (_event_handler)
                _event_handler();
        }
        else if (_revents & EPOLLERR)
        {
            // 异常事件
            if (_exception_handler)
                _exception_handler();
        }
        else if (_revents & EPOLLHUP)
        {
            // 挂断事件
            if (_close_handler)
                _close_handler();
        }
        else
        { /*QAQ*/
        }
    }
};
#define EPOLL_CREATE_FLAG_IGNORE 64
#define MAX_STRUCT_EPOLL_EVENT_SIZE 1024

class Epoller
{
private:
    int _evfd;
    struct epoll_event _revents[MAX_STRUCT_EPOLL_EVENT_SIZE];
    std::unordered_map<int, Channel *> _finder;

private:
    bool _Modify(Channel *channel, int op)
    {
        struct epoll_event ev;
        ev.data.fd = channel->SockFd();
        ev.events = channel->Events();
        int res = (op == EPOLL_CTL_DEL ? ::epoll_ctl(_evfd, op, channel->SockFd(), nullptr)
                                       : (::epoll_ctl(_evfd, op, channel->SockFd(), &ev)));
        if (res < 0)
        {
            LOG(ERROR, "epoll oper fd events failed!,error = %s\n", strerror(errno));
            return false;
        }
        LOG(DEBUG, "epoll oper fd events success!\n");
        return true;
    }

public:
    Epoller()
    {
        _evfd = ::epoll_create(EPOLL_CREATE_FLAG_IGNORE);
        if (_evfd < 0)
        {
            LOG(FATAL, "epoll_create error!,error = %s\n", strerror(errno));
            abort();
        }
        LOG(DEBUG, "epoll_create success!\n");
    }
    ~Epoller()
    {
    }
    // 新增事件监控
    bool AddToEventsMonitoring(Channel *channel)
    {
        if (!_Modify(channel, EPOLL_CTL_ADD))
            abort();
        _finder.insert(std::make_pair(channel->SockFd(), channel));
        return true;
    }
    // 修改事件监控
    bool ModifyToEventsMonitoring(Channel *channel)
    {
        auto pos = _finder.find(channel->SockFd());
        if (pos != _finder.end())
            return _Modify(channel, EPOLL_CTL_MOD);
        return AddToEventsMonitoring(channel);
    }
    // 删除事件监控
    bool DeleteToEventsMonitoring(Channel *channel)
    {
        auto pos = _finder.find(channel->SockFd());
        if (pos != _finder.end())
        {
            _Modify(channel, EPOLL_CTL_DEL);
            // 从finder中移除
            _finder.erase(channel->SockFd());
            return true;
        }
        return false;
    }
    // 开始监控，并返回活跃的Channel对象地址
    void Poll(std::vector<Channel *> *actives, int timeout)
    {
        int size = ::epoll_wait(_evfd, _revents, MAX_STRUCT_EPOLL_EVENT_SIZE, timeout);
        if (size < 0)
        {
            if (errno == EINTR)
                return; // 被信号中断
            LOG(FATAL, "epoll_wait error!,error = %s\n", strerror(errno));
            // 生成临时转储文件
            abort();
        }
        LOG(DEBUG, "epoll_wait return success!\n");
        for (int i = 0; i < size; i++)
        {
            auto iter = _finder.find(_revents[i].data.fd);
            if (iter == _finder.end())
            {
                LOG(FATAL, "The managed channel has encountered an error!\n");
                abort();
            }
            iter->second->SetRevents(_revents[i].events);
            actives->push_back(iter->second);
        }
        return;
    }
};
void Channel::Remove()
{
    _poller->DeleteToEventsMonitoring(this);
}
void Channel::Modify()
{
    _poller->ModifyToEventsMonitoring(this);
}