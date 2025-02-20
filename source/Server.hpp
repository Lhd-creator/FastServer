#pragma once
#include <iostream>
#include <string>
#include <mutex>
#include <thread>
#include <ctime>
#include <memory>
#include <condition_variable>
#include <unordered_map>
#include <cstdio>
#include <fstream>
#include <functional>
#include <cstdarg>
#include <cstdint>
#include <vector>
#include <cassert>
#include <cstring>
#include <typeinfo>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <cstdlib>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/timerfd.h>
#include <pthread.h>

/*这是一个基于事件驱动型的reactor服务器框架*/

// 缓冲区大小
#define SIZE 1024
#define TIMTSIZE 512
// Buffer缓冲区初始的大小
#define BUFFER_DEFAULT_SIZE 1024
// 大于0即可
#define EPOLL_CREATE_EFFICTIVE_FLAG 64
// epoll_wait接口就绪返回的事件个数最大值
#define MAX_STRUCT_EPOLL_EVENT_SIZE 1024
// 默认的就绪队列最大值
#define DEFAULT_BACKQUEUE_MAX 8
// 默认的socket描述符
#define DEFAULTSOCKFD -1
// 日志
// 日志等级和打印模式
const std::string DEFAULTSTR = "Log.txt";
enum
{
    DEBUG = 1,
    INFO,
    WARNING,
    ERROR,
    FATAL,
    _SCREEN_TYPE_,
    _FILE_TYPE
};
struct Logmessage
{
    std::string _level; // 等级
    pid_t _pid;
    std::string _filename;   // 文件名
    int _filenumber;         // 行号
    std::string _curr_time;  // 获取日志信息出现的时间
    std::string _logmessage; // 信息
};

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
std::string GetCurrTime()
{
    time_t now_time = time(nullptr);
    struct tm *curr_time = localtime(&now_time);
    // 转换为string格式
    char buf[128];
    snprintf(buf, sizeof(buf), "%d-%02d-%02d %02d:%02d:%02d",
             curr_time->tm_year + 1900, curr_time->tm_mon + 1, curr_time->tm_mday, curr_time->tm_hour, curr_time->tm_min, curr_time->tm_sec);
    return buf;
}
class Log
{
    void LogMsgToScreen(const Logmessage &logmsg)
    {
        printf("[%s][%d][%s][%d][%s] %s",
               logmsg._level.c_str(),
               logmsg._pid, logmsg._filename.c_str(),
               logmsg._filenumber,
               logmsg._curr_time.c_str(),
               logmsg._logmessage.c_str());
    }
    void LogMsgToFile(const Logmessage &logmsg)
    {
        char buf_info[2048] = "\0";
        snprintf(buf_info, sizeof(buf_info), "[%s][%d][%s][%d][%s] %s",
                 logmsg._level.c_str(),
                 logmsg._pid, logmsg._filename.c_str(),
                 logmsg._filenumber, logmsg._curr_time.c_str(),
                 logmsg._logmessage.c_str());
        /*--系统调用版本--*/
        // int fd = open(_logfile.c_str(),O_CREAT | O_WRONLY | O_APPEND,0666);
        // if(fd < 0)
        // {
        //     perror("open");
        //     return;
        // }
        // write(fd,buf_info,sizeof(buf_info));

        /*--c++提供的fstream--*/
        std::ofstream out;
        out.open(_logfile, std::ios::out | std::ios::app | std::ios::binary);
        if (!out.is_open())
            return;
        out.write(buf_info, sizeof(buf_info));
        out.close();
    }
    void FlushLogMsg(int level, const Logmessage &logmsg)
    {
        // c++11的锁
        //  _mutex.lock();
        // RAII类型的锁
        std::unique_lock<std::mutex> lock(_mtx);
        switch (_type)
        {
        case _SCREEN_TYPE_:
            LogMsgToScreen(logmsg);
            break;
        case _FILE_TYPE:
            LogMsgToFile(logmsg);
            break;
        }
    }
    Log(const std::string &logfile = DEFAULTSTR) : _logfile(logfile), _type(_SCREEN_TYPE_)
    {
    }

public:
    Log(const Log &lg) = delete;
    Log(Log &lg) = delete;
    Log(Log &&lg) = delete;
    void ModPrintFormat(int type)
    {
        std::unique_lock<std::mutex> lock(_mtx);
        _type = type;
    }
    void LogMessage(int level, std::string filename, int filenumber, const char *format, ...) // 注意-->可变函数参数
    {
        if (level == DEBUG && _isopen)
            return;
        Logmessage msg;
        msg._level = LevelToString(level);
        msg._filename = filename;
        msg._pid = getpid();
        msg._filenumber = filenumber;
        msg._curr_time = GetCurrTime();
        // 注意：取出可变参数的固定写法
        va_list _ap;           // 创建变量,本质是一个指针
        va_start(_ap, format); // 将参数列表中离...最近的确定的参数传入
        char log_info[512];
        vsnprintf(log_info, sizeof(log_info), format, _ap);
        va_end(_ap); // 销毁_ap
        msg._logmessage = log_info;
        FlushLogMsg(level, msg);
    }
    ~Log()
    {
    }
    void EnableFiltration(bool flag)
    {
        std::unique_lock<std::mutex> lock(_mtx);
        _isopen = flag;
    }
    static Log *GetInstance(const std::string &logfile = DEFAULTSTR)
    {
        // 双重检查锁定模式
        if (_lg == nullptr)
        {
            std::unique_lock<std::mutex> lock(_static_mtx);
            if (_lg == nullptr)
            {
                _lg = new Log(logfile);
            }
        }
        return _lg;
    }

private:
    static Log *_lg;
    int _type;
    std::string _logfile;
    std::mutex _mtx;
    static std::mutex _static_mtx;
    bool _isopen = false;
};
std::mutex Log::_static_mtx;
Log *Log::_lg = nullptr;
static std::unique_ptr<Log> _ptr(Log::GetInstance());
// 打开过滤器
#define EnabelFILTRATION()            \
    do                                \
    {                                 \
        _ptr->EnableFiltration(true); \
    } while (0)
// 关闭过滤器
#define ClOSEFILTRATION                \
    do                                 \
    {                                  \
        _ptr->EnableFiltration(false); \
    } while (0)
#define LOG(level, format, ...)                                             \
    do                                                                      \
    {                                                                       \
        _ptr->LogMessage(level, __FILE__, __LINE__, format, ##__VA_ARGS__); \
    } while (0)

#define LOGTOSCREEN(level, format, ...)                                     \
    do                                                                      \
    {                                                                       \
        _ptr->ModPrintFormat(_SCREEN_TYPE_);                                \
        _ptr->LogMessage(level, __FILE__, __LINE__, format, ##__VA_ARGS__); \
    } while (0)

#define LOGTOFILE(level)                  \
    do                                    \
    {                                     \
        _ptr->ModPrintFormat(_FILE_TYPE); \
    } while (0)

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
// 封装的Tcp_Socket--可考虑使用模板方法模式封装udp_socket
class Socket
{
private:
    int _sockfd;

public:
    Socket(int sockfd = DEFAULTSOCKFD) : _sockfd(sockfd)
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
    bool ListenSocket(int backqueue = DEFAULT_BACKQUEUE_MAX)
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
        server.sin_port = ::htons(serverport);
        int n = ::connect(_sockfd, (struct sockaddr *)&server, sizeof(server));
        if (n < 0)
        {
            LOG(ERROR, "client connection server failed: %s\n", strerror(errno));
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
        if (n <= 0)
        {
            if (errno == EINTR || errno == EAGAIN)
            {
                return 0;
            }
            LOG(ERROR, "socket recv error!\n");
            return -1;
        }
        // 由外部判断是否发送成功
        return n;
    }
    ssize_t NoBlockSend(void *buffer, size_t len)
    {
        return Send(buffer, len, MSG_DONTWAIT);
    }
    ssize_t Send(const void *buffer, size_t len, int flag = 0)
    {
        if (len == 0)
            return 0;
        errno = 0;
        ssize_t n = ::send(_sockfd, buffer, len, flag);
        if (n <= 0)
        {
            if (errno == EINTR || errno == EAGAIN)
            {
                return 0;
            }
            LOG(ERROR, "socket send error!\n");
            return -1;
        }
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
        ReuseAddress();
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
class EventLoop;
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
    EventLoop *_eventloop;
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
    Channel(EventLoop *eventloop, int sockfd = DEFAULTSOCKFD)
        : _sockfd(sockfd),
          _eventloop(eventloop),
          _events(0),
          _revents(0)
    {
    }
    ~Channel()
    {
    }
    // 从内核中移除fd关心
    void Remove();
    // 修改事件关心
    void Modify();
    // 判断当前Channel是否有效
    bool IsEffective();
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
    // 设置对描述符的读事件监控
    void EnableReadEventMonitoring()
    {
        _events |= EPOLLIN;
        Modify();
    }
    // 设置对描述符的写事件监控
    void EnableWriteEventMonitoring()
    {
        _events |= EPOLLOUT;
        Modify();
    }
    // 禁用描述符读事件监控
    void DisableReadEventMonitoring()
    {
        _events &= (~EPOLLIN);
        Modify();
    }
    // 禁用描述符写事件监控
    void DisableWriteEventMonitoring()
    {
        _events &= (~EPOLLOUT);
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
        if ((IsEffective()) && ((_revents & EPOLLIN) || (_revents & EPOLLRDHUP) || (_revents & EPOLLPRI)))
        {
            // 不管有没有事件触发，只要_event_handler不为空就执行,用于刷新事件活跃度;
            if (_event_handler)
            {
                LOG(DEBUG, "执行_event_handler回调!\n");
                _event_handler();
            }
            // 读事件就绪
            if (_read_handler)
            {
                LOG(DEBUG, "读事件就绪!\n");
                _read_handler();
            }
        }
        if ((IsEffective()) && (_revents & EPOLLOUT))
        {
            if (_event_handler)
            {
                LOG(DEBUG, "执行_event_handler回调!\n");
                _event_handler();
            }
            // 写事件就绪
            if (_write_handler)
            {
                LOG(DEBUG, "写事件就绪!\n");
                _write_handler();
            }
        }
        else if ((IsEffective()) && _revents & EPOLLERR && _exception_handler)
        {
            // 异常事件
            LOG(DEBUG, "异常事件触发!\n");
            if (_event_handler)
            {
                LOG(DEBUG, "执行_event_handler回调!\n");
                _event_handler();
            }
            _exception_handler();
        }
        else if ((IsEffective()) && (_revents & EPOLLHUP) && _close_handler)
        {
            // 挂断事件
            LOG(DEBUG, "连接挂断!\n");
            if (_event_handler)
            {
                LOG(DEBUG, "执行_event_handler回调!\n");
                _event_handler();
            }
            _close_handler();
        }
        else
        {
            /*QAQ---不知道该写啥*/
        }
    }
};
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
        int res = (op == EPOLL_CTL_DEL ? (::epoll_ctl(_evfd, op, channel->SockFd(), nullptr))
                                       : (::epoll_ctl(_evfd, op, channel->SockFd(), &ev)));
        if (res < 0)
        {
            LOG(ERROR, "epoll oper fd events failed!,error = %s\n", strerror(errno));
            return false;
        }
        if (res == 0)
            LOG(DEBUG, "epoll oper fd events success!,fd = %d\n", channel->SockFd());
        return true;
    }

public:
    Epoller()
    {
        _evfd = ::epoll_create(EPOLL_CREATE_EFFICTIVE_FLAG);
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
    bool IsExists(int fd)
    {
        auto pos = _finder.find(fd);
        if (pos != _finder.end())
            return true;
        return false;
    }
    // 修改或者新增事件监控
    bool ModifyToEventsMonitoring(Channel *channel)
    {
        bool ret = IsExists(channel->SockFd());
        if (ret == true)
        {
            return _Modify(channel, EPOLL_CTL_MOD);
        }
        else
        {
            _finder.insert(std::make_pair(channel->SockFd(), channel));
            return _Modify(channel, EPOLL_CTL_ADD);
        }
    }
    // 删除事件监控
    bool DeleteToEventsMonitoring(Channel *channel)
    {
        bool ret = IsExists(channel->SockFd());
        if (ret == true)
        {
            LOG(DEBUG, "DeleteToEventsMonitoring: %d\n", channel->SockFd());
            _Modify(channel, EPOLL_CTL_DEL);
            // 从finder中移除
            _finder.erase(channel->SockFd());
            return true;
        }
        LOG(DEBUG, "未删除 = %d\n", channel->SockFd());
        return false;
    }
    // 开始监控，并返回活跃的Channel对象地址
    void Poll(std::vector<Channel *> *actives, int timeout = -1)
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

// 定时器时间轮
using timeTask_t = std::function<void()>;
using Release_t = std::function<void()>;
// 任务类
struct TimerTask
{
    uint64_t _id;           // 任务对象的id--外部设置
    uint32_t _timeout;      // 超时时间--外部设置
    timeTask_t _task_cb;    // 析构时执行的回调方法--外部设置
    Release_t _release_cb;  // 从时间轮中移除TimeTask对象
    bool _iscancel = false; // 表示任务事都取消？--true == 是 false == 否
    TimerTask(uint64_t id, uint32_t timeout, const timeTask_t &task) : _id(id), _timeout(timeout), _task_cb(task)
    {
    }
    ~TimerTask()
    {
        // 析构时执行回调方法--断开超时链接
        if (!_iscancel)
            _task_cb();
        // 执行完从时间轮中移除
        _release_cb();
    }
    // 设置释放资源的回调方法
    void SetReleaseCb(const Release_t release)
    {
        _release_cb = release;
    }
    // 取消本任务
    void Cancel()
    {
        _iscancel = true;
    }
};
// 时间轮刻度等级
static const int SECOND_WHEEL = 60;
static const int MINUTE_WHEEL = 60;
static const int HOUR_WHEEL = 24;
// 时间轮定时器
class TimeWheel
{
private:
    using TaskPtr = std::shared_ptr<TimerTask>;
    using WeakTaskPtr = std::weak_ptr<TimerTask>;
    static int CreateTimerfd()
    {
        int timerfd = ::timerfd_create(CLOCK_MONOTONIC, 0);
        if (timerfd < 0)
        {
            LOG(FATAL, "timerfd_create error!\n");
            abort();
        }
        // 设置第一次的超时时间
        struct itimerspec settime;
        settime.it_value.tv_sec = 1;
        settime.it_value.tv_nsec = 0;

        // 设置第一次之后的超时时间
        settime.it_interval.tv_sec = 1;
        settime.it_interval.tv_nsec = 0;
        int res = ::timerfd_settime(timerfd, 0, &settime, nullptr);
        if (res < 0)
        {
            LOG(FATAL, "timerfd_settime error!\n");
            abort();
        }
        return timerfd;
    }
    // 先读取定时器内容
    void ReadTimer()
    {
        uint64_t flag = 0;
        ssize_t n = ::read(_timerfd, &flag, sizeof(flag));
        if (n < 0)
        {
            LOG(ERROR, "read error!\n");
            abort();
        }
    }
    // 外界调用该函数--1s/次
    void RunTimeTask()
    {
        _tick = (_tick + 1) % _capacity;
        // 析构该位置挂载的所有任务对象
        _wheels[_tick].clear();
    }
    // 读取 + 执行
    void OnTime()
    {
        ReadTimer();
        RunTimeTask();
    }
    // 向时间轮添加任务对象
    void AddTimeTaskToLoop(uint64_t id, uint32_t timeout, const timeTask_t &task)
    {
        // 构建TimerTask对象
        TaskPtr newTaskTPtr(new TimerTask(id, timeout, task));
        newTaskTPtr->SetReleaseCb(std::bind(&TimeWheel::RemoveTaskInTimeWheel, this, id));
        // 添加进时间轮
        int pos = (_tick + timeout) % _capacity;
        _wheels[pos].push_back(newTaskTPtr);
        // 添加进查找表
        _timers[id] = WeakTaskPtr(newTaskTPtr);
    }
    // 延迟/刷新任务执行的时间
    void FlushTaskTimeToLoop(uint64_t id)
    {
        auto pos = _timers.find(id);
        if (pos == _timers.end())
        {
            return;
        }
        // 获取被weak_ptr管理的对象
        TaskPtr ptr = _timers[id].lock();
        // 计算新的时钟位置
        int newpos = (_tick + ptr->_timeout) % _capacity;
        // 重新添加
        _wheels[newpos].push_back(ptr);
    }
    // 取消任务
    void CancelTimeTaskToLoop(uint64_t id)
    {
        auto pos = _timers.find(id);
        if (pos == _timers.end())
        {
            return;
        }
        TaskPtr ptr = _timers[id].lock();
        if (ptr)
            ptr->Cancel();
    }
    // 从时间轮中移除任务对象
    void RemoveTaskInTimeWheel(uint64_t id)
    {
        auto pos = _timers.find(id);
        if (pos != _timers.end())
        {
            _timers.erase(id);
        }
    }

private:
    // 时间轮
    std::vector<std::vector<TaskPtr>> _wheels;
    // 指针--指向的时钟位置任务被执行
    int _tick;
    // 时间轮的最大延迟时间
    int _capacity;
    // 通过id找到weak_ptr管理的TimerTask对象--解决循环引用
    std::unordered_map<uint64_t, WeakTaskPtr> _timers;
    // 定时器fd
    int _timerfd;
    // 挂载channel的eventloop
    EventLoop *_loop;
    // 监控定时器fd的channel
    std::unique_ptr<Channel> _time_channel;

public:
    TimeWheel(EventLoop *loop, int timelevel = SECOND_WHEEL)
        : _tick(0),
          _capacity(timelevel),
          _wheels(timelevel),
          _timerfd(CreateTimerfd()),
          _loop(loop),
          _time_channel(std::make_unique<Channel>(_loop, _timerfd))
    {
        _time_channel->SetReadEventHandleCallBack(std::bind(&TimeWheel::OnTime, this));
        _time_channel->EnableReadEventMonitoring();
    }
    // 删除任务对象
    void DeleteTaskObjInTimeWheel(uint64_t id);
    // 向eventloop中添加任务
    void AddTimerTask(uint64_t id, uint32_t timeout, const timeTask_t &task_cb);
    void FlushTaskTime(uint64_t id);
    void CancelTask(uint64_t id);
    // 只能在组件内调用，有线程安全的问题
    bool HasTimer(uint64_t id)
    {
        auto pos = _timers.find(id);
        if (pos != _timers.end())
        {
            return true;
        }
        return false;
    }
};
// 事件处理循环模块
// 通过eventfd用于实现事件通知
/*eventfd: 功能：创建一个eventfd对象，实现对象通知，进行IO时，只允许数据是8字节的大小*/
/*!!--需要一个任务队列,先将事件触发的事件处理回调压入任务队列中，
等所有的事件触发完毕，再依次取出任务队列中的任务---*/
class EventLoop
{
private:
    // 线程id--用于判断当前的任务是否在任务池中
    std::thread::id _thread_id;
    // 任务类型
    using Event_Loop_t = std::function<void()>;
    // 任务池
    std::vector<Event_Loop_t> _taskpool;
    std::mutex _mtx;
    // 用于事件通知的eventfd
    int _eventfd;
    // 对事件进行管理
    Epoller _poller;
    // 管理的Channel对象
    std::unique_ptr<Channel> _channel;
    TimeWheel _time_wheel;

private:
    // 执行任务队列中的所有任务
    void RunAllTask()
    {
        std::vector<Event_Loop_t> tasks;
        {
            std::unique_lock<std::mutex> mtx(_mtx);
            _taskpool.swap(tasks);
        }
        // 执行任务
        for (auto &task : tasks)
        {
            task();
        }
    }
    static int CreateEventfd()
    {
        int efd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
        if (efd < 0)
        {
            LOG(FATAL, "create eventfd failed!\n");
            abort();
        }
        return efd;
    }
    // 对eventfd读取数据，是Channel的读事件处理的回调函数
    void ReadEventfd()
    {
        errno = 0;
        uint64_t val = 0;
        ssize_t n = ::read(_eventfd, &val, sizeof(val));
        if (n < 0)
        {
            if (errno == EINTR)
                return;
            LOG(FATAL, "eventfd not read\n");
            abort();
        }
    }
    // 向eventfd写入数据，唤醒阻塞的线程
    void WakeEventfd()
    {
        errno = 0;
        uint64_t val = 1;
        ssize_t n = ::write(_eventfd, &val, sizeof(val));
        if (n < 0)
        {
            if (errno == EINTR)
                return;
            LOG(FATAL, "eventfd not write\n");
            abort();
        }
    }

public:
    EventLoop()
        : _thread_id(std::this_thread::get_id()),
          _eventfd(CreateEventfd()),
          _channel(std::make_unique<Channel>(this, _eventfd)),
          _time_wheel(this)
    {
        _channel->SetReadEventHandleCallBack(std::bind(&EventLoop::ReadEventfd, this));
        _channel->EnableReadEventMonitoring();
    }
    ~EventLoop()
    {
    }
    bool IsExistsToFd(int fd)
    {
        return _poller.IsExists(fd);
    }
    // 判断当前任务是否在当前线程中，在就直接执行，不是则压入队列
    void RunInLoop(const Event_Loop_t &task)
    {
        if (IsInLoop())
        {
            return task();
        }
        else
        {
            return PushTaskToLoop(task);
        }
    }
    // 压入队列的操作
    void PushTaskToLoop(const Event_Loop_t &task)
    {
        {
            std::unique_lock<std::mutex> mtx(_mtx);
            _taskpool.push_back(task);
        }
        // 生产者--消费者
        // 唤醒阻塞的线程去执行任务
        WakeEventfd();
    }
    // 判断当前线程是否在Loop中
    bool IsInLoop()
    {
        return std::this_thread::get_id() == _thread_id;
    }
    bool AssertInLoop()
    {
        assert(std::this_thread::get_id() == _thread_id);
    }
    /*对事件的操作方法集*/
    // 修改或增加
    bool UpdateEvents(Channel *channel)
    {
        return _poller.ModifyToEventsMonitoring(channel);
    }
    // 移除
    bool RemoveEvents(Channel *channel)
    {
        return _poller.DeleteToEventsMonitoring(channel);
    }
    // 添加任务进时间轮
    void PushTaskInTimer(uint64_t id, uint32_t timeout, const Event_Loop_t &task_cb)
    {
        return _time_wheel.AddTimerTask(id, timeout, task_cb);
    }
    // 刷新事件执行时间
    void DelayStartTaskTime(uint64_t id)
    {
        return _time_wheel.FlushTaskTime(id);
    }
    // 取消任务
    void CancelTask(uint64_t id)
    {
        return _time_wheel.CancelTask(id);
    }
    // 是否存在某个任务
    bool HasTask(uint64_t id)
    {
        return _time_wheel.HasTimer(id);
    }
    // 启动事件循环--one thread once loop
    void Start()
    {
        while (true)
        {
            // 1.先监控事件
            std::vector<Channel *> actives;
            _poller.Poll(&actives);
            // 处理就绪事件
            for (auto &channel : actives)
            {
                channel->HandleEvents();
            }
            // 执行任务队列的任务
            RunAllTask();
        }
    }
};

// LoopThread模块
class LoopThread
{
private:
    std::thread _thread;
    EventLoop *_loop;
    std::mutex _mtx;
    std::condition_variable _cond;

private:
    void HandlerThread()
    {
        EventLoop loop;
        {
            std::unique_lock<std::mutex> lock(_mtx);
            _loop = &loop;
            _cond.notify_all();
        }
        loop.Start();
    }

public:
    LoopThread() : _thread(&LoopThread::HandlerThread, this), _loop(nullptr)
    {
    }
    // 获取一个线程内部的EventLoop
    EventLoop *GetEventLoop()
    {
        EventLoop *loop = nullptr;
        {
            std::unique_lock<std::mutex> lock(_mtx);
            _cond.wait(lock, [&]()
                       { return _loop != nullptr; });
            loop = _loop;
        }
        return loop;
    }
};
// 线程池--RR轮转
class LoopThreadPool
{
private:
    // 线程数量
    int _thread_count;
    int _next_idx;
    EventLoop *_base_loop;
    std::vector<LoopThread *> _threads;
    std::vector<EventLoop *> _loops;

public:
    LoopThreadPool(EventLoop *base_loop) : _base_loop(base_loop), _next_idx(0), _thread_count(0)
    {
    }
    void SetThreadCount(int count)
    {
        _thread_count = count;
    }
    void Create()
    {
        if (_thread_count > 0)
        {
            _threads.resize(_thread_count);
            _loops.resize(_thread_count);
            for (int i = 0; i < _thread_count; i++)
            {
                _threads[i] = new LoopThread();
                _loops[i] = _threads[i]->GetEventLoop();
            }
        }
    }
    EventLoop *DistrEventLoop()
    {
        // RR轮转
        if (_thread_count == 0)
            return _base_loop;
        _next_idx = (_next_idx + 1) % _thread_count;
        return _loops[_next_idx];
    }
};
class Any
{
private:
    // 内部父类
    class Holder
    {
    public:
        virtual const std::type_info &Type() = 0;
        virtual Holder *Clone() = 0;
    };
    // 模板子类
    template <class T>
    class PlaceHolders : public Holder
    {
    public:
        PlaceHolders(const T &val) : _val(val) {}
        ~PlaceHolders()
        {
        }
        const std::type_info &Type() override
        {
            return typeid(T);
        }
        Holder *Clone() override
        {
            return new PlaceHolders(_val);
        }

    public:
        T _val;
    };
    Any &Swap(Any &other)
    {
        std::swap(_obj, other._obj);
        return *this;
    }
    Holder *_obj = nullptr;

public:
    Any() {}
    ~Any()
    {
        if (_obj)
            delete _obj;
    }
    Any(const Any &other) : _obj(other._obj ? (other._obj)->Clone() : nullptr)
    {
    }
    template <typename T>
    Any(const T &val)
    {
        if (_obj == nullptr)
            _obj = new PlaceHolders<T>(val);
    }
    // 获取any管理的资源
    template <typename T>
    T *get()
    {
        assert(typeid(T) == _obj->Type() && _obj != nullptr);
        return &((PlaceHolders<T> *)_obj)->_val;
    }
    // 重载赋值
    Any &operator=(const Any &other)
    {
        Any(other).Swap(*this);
        return *this;
    }
    template <typename T>
    Any &operator=(const T &val)
    {
        Any(val).Swap(*this);
        return *this;
    }
};
// 连接模块
enum class Connection_Statu
{
    // 链接关闭状态
    DISCONNECTED,
    // 连接中状态
    CONNECTING,
    // 连接成功状态
    CONNECTED,
    // 待关闭状态
    DISCONNECTING
};
static const int MAX_BUFF_SIZE = 65536;
class Connection;
using ConnectionPtr = std::shared_ptr<Connection>;

class Connection : public std::enable_shared_from_this<Connection>
{
private:
    // 每个连接的唯一id标识
    uint64_t _con_id;
    // 事件循环处理器
    EventLoop *_loop;
    // 分配的套接字
    int _sockfd;
    // 是否启动非活跃连接销毁
    bool _enable_inactive_release;
    // 事件管理器
    Channel _channel;
    // 接收缓冲区
    Buffer _recv_buff;
    // 发送缓冲区
    Buffer _send_buff;
    // 分配的套接字管理器
    Socket _socket;
    // 上下文处理器
    Any _context;
    // 当前链接的状态
    Connection_Statu _con_statu;
    // 回调方法集
    // 连接成功后该调用的方法
    using ConnectedCallBack = std::function<void(const ConnectionPtr &)>;
    // 业务处理回调方法
    using OnMessageCallBack = std::function<void(const ConnectionPtr &, Buffer *buff)>;
    using CloseCallBack = std::function<void(const ConnectionPtr &)>;
    using AnyEventCallBack = std::function<void(const ConnectionPtr &)>;
    ConnectedCallBack _connected_cb;
    OnMessageCallBack _message_cb;
    CloseCallBack _close_cb;
    AnyEventCallBack _event_cb;
    CloseCallBack _server_close_cb;

private:
    void SendInLoop(Buffer buff)
    {
        if (_con_statu == Connection_Statu::DISCONNECTED)
            return;
        _send_buff.WriteBufferAndPush(buff);
        // 启动写事件监控
        if (_channel.IsWriteable() == false)
        {
            _channel.EnableWriteEventMonitoring();
        }
    }
    // 实际释放的接口
    void ReleaseInLoop()
    {
        // 1.更改状态
        _con_statu = Connection_Statu::DISCONNECTED;
        // 2.移除事件监控
        _channel.Remove();
        // 3.关闭描述符
        _socket.Close();
        // 4.如果定时器中还存在任务就取消
        if (_loop->HasTask(_con_id))
            CancelInactiveReleaseInLoop();
        // 5.调用关闭回调函数
        if (_close_cb)
            _close_cb(shared_from_this());
        // 移除服务器内部的管理信息
        if (_server_close_cb)
            _server_close_cb(shared_from_this());
    }
    void ShutDownInLoop()
    {
        _con_statu = Connection_Statu::DISCONNECTING;
        if (_recv_buff.ReadAbleSize() > 0)
        {
            if (_message_cb)
            {
                _message_cb(shared_from_this(), &_recv_buff);
            }
        }
        if (_send_buff.ReadAbleSize() > 0)
        {
            // 启动写事件监控
            if (_channel.IsWriteable() == false)
            {
                _channel.EnableWriteEventMonitoring();
            }
        }
        if (_send_buff.ReadAbleSize() == 0)
        {
            ReleaseInLoop();
        }
    }
    void EnableInactiveReleaseInLoop(int sec)
    {
        _enable_inactive_release = true;
        // 2.添加定时销毁任务
        // 如果存在则刷新
        if (_loop->HasTask(_con_id))
        {
            _loop->DelayStartTaskTime(_con_id);
        }
        // 不存在就新增
        _loop->PushTaskInTimer(_con_id, sec, std::bind(&Connection::ReleaseInLoop, this));
    }
    // 取消非活跃连接销毁
    void CancelInactiveReleaseInLoop()
    {
        _enable_inactive_release = false;
        if (_loop->HasTask(_con_id))
        {
            _loop->CancelTask(_con_id);
        }
    }
    void UpdateInLoop(const Any &context,
                      const ConnectedCallBack &con_cb,
                      const OnMessageCallBack &msg_cb,
                      const CloseCallBack &close_cb,
                      const AnyEventCallBack &event_cb)
    {
        _context = context;
        _connected_cb = con_cb;
        _message_cb = msg_cb;
        _close_cb = close_cb;
        _event_cb = event_cb;
    }
    // 获取连接之后的操作
    void ConfigAndStartReadInLoop()
    {
        // 1.判断状态是否是CONNECTING
        assert(_con_statu == Connection_Statu::CONNECTING);
        _con_statu = Connection_Statu::CONNECTED;
        // 启动读事件监控
        _channel.EnableReadEventMonitoring();
        if (_connected_cb)
        {
            _connected_cb(shared_from_this());
        }
    }
    void HandleRead()
    {
        char buff[MAX_BUFF_SIZE];
        ssize_t n = _socket.NoBlockRecv(buff, MAX_BUFF_SIZE - 1);
        if (n < 0)
        {
            return ShutDownInLoop();
        }
        // 将数据放入输入缓冲区
        _recv_buff.WriteAndPush(buff, n);
        if (_recv_buff.ReadAbleSize() > 0)
        {
            return _message_cb(shared_from_this(), &_recv_buff);
        }
    }
    void HandleWrite()
    {
        ssize_t n = _socket.NoBlockSend(_send_buff.ReadPosition(), _send_buff.ReadAbleSize());
        if (n < 0)
        {
            // 发送数据失败就关闭连接
            if (_recv_buff.ReadAbleSize() > 0)
            {
                _message_cb(shared_from_this(), &_recv_buff);
            }
            // 真正关闭连接
            return ReleaseInLoop();
        }
        _send_buff.MoveReadOffset(n);
        // 没数据了,就关闭写事件监控
        if (_send_buff.ReadAbleSize() == 0)
        {
            _channel.DisableWriteEventMonitoring();
            if (_con_statu == Connection_Statu::DISCONNECTING)
            {
                return ReleaseInLoop();
            }
        }
        return;
    }
    // 触发挂断事件
    void HandleClose()
    {
        if (_recv_buff.ReadAbleSize() > 0)
        {
            _message_cb(shared_from_this(), &_recv_buff);
        }
        return ReleaseInLoop();
    }
    void HandleError()
    {
        return HandleClose();
    }
    // 刷新连接的活跃度/销毁
    void HandleEvent()
    {
        if (_enable_inactive_release == true)
        {
            _loop->DelayStartTaskTime(_con_id);
        }
        if (_event_cb)
            _event_cb(shared_from_this());
    }

public:
    Connection(EventLoop *loop, uint64_t con_id, int sockfd)
        : _loop(loop),
          _con_id(con_id),
          _sockfd(sockfd),
          _channel(loop, sockfd),
          _enable_inactive_release(false),
          _con_statu(Connection_Statu::CONNECTING),
          _socket(sockfd)
    {
        _channel.SetCloseHandleCallBack(std::bind(&Connection::HandleClose, this));
        _channel.SetEventHandleCallBack(std::bind(&Connection::HandleEvent, this));
        _channel.SetExceptEventHandleCallBack(std::bind(&Connection::HandleError, this));
        _channel.SetReadEventHandleCallBack(std::bind(&Connection::HandleRead, this));
        _channel.SetWriteEventHandleCallBack(std::bind(&Connection::HandleWrite, this));
    }
    ~Connection()
    {
        LOG(DEBUG, "RELEASE CONNECTION:%p\n", this);
    }
    // 将待发送数据填入缓冲区，并且设置写事件监控
    void Send(const char *data, size_t len)
    {
        // data有可能是临时空间，避免空间被释放
        Buffer buff;
        buff.WriteAndPush(data, len);
        _loop->RunInLoop(std::bind(&Connection::SendInLoop, this, buff));
    }
    // 要等到缓冲区清空才能释放连接
    void ShutDown()
    {
        _loop->RunInLoop(std::bind(&Connection::ShutDownInLoop, this));
    }
    // 启用非活跃连接
    void EnableInactiveRelease(int sec)
    {
        _loop->RunInLoop(std::bind(&Connection::EnableInactiveReleaseInLoop, this, sec));
    }
    void CancelInactiveRelease()
    {
        _loop->RunInLoop(std::bind(&Connection::CancelInactiveReleaseInLoop, this));
    }
    // 协议切换--非线程安全
    void Update(const Any &context,
                const ConnectedCallBack &con_cb,
                const OnMessageCallBack &msg_cb,
                const CloseCallBack &close_cb,
                const AnyEventCallBack &event_cb)
    {
        _loop->AssertInLoop();
        _loop->RunInLoop(std::bind(&Connection::UpdateInLoop, this, context, con_cb, msg_cb, close_cb, event_cb));
    }
    void SetConnectedCallBack(const ConnectedCallBack &con_cb)
    {
        _connected_cb = con_cb;
    }
    void SetOnMessageCallBack(const OnMessageCallBack &msg_cb)
    {
        _message_cb = msg_cb;
    }
    void SetCloseCallBack(const CloseCallBack &close_cb)
    {
        _close_cb = close_cb;
    }
    void SetServerCloseCallBack(const CloseCallBack &close_cb)
    {
        _server_close_cb = close_cb;
    }
    void SetAnyEventCallBack(const AnyEventCallBack &event_cb)
    {
        _event_cb = event_cb;
    }
    // 获取私有成员
    int Fd()
    {
        return _sockfd;
    }
    int Id()
    {
        return _con_id;
    }
    Any *Context()
    {
        return &_context;
    }
    bool IsConnected()
    {
        return _con_statu == Connection_Statu::CONNECTED;
    }
    void SetContext(const Any &context)
    {
        _context = context;
    }
    // 连接就绪后，对kConnection的Channel进行设置,启动读监控，并调用ConnectedCallBack函数
    void ConfigAndStartRead()
    {
        _loop->RunInLoop(std::bind(&Connection::ConfigAndStartReadInLoop, this));
    }
};

// Accepter模块
class Accepter
{
private:
    Socket _listensocket;
    // 事件管理器
    Channel _accepter_channel;
    // 事件监控器
    EventLoop *_loop;
    using AccepterCallBack = std::function<void(int)>;
    AccepterCallBack _accept_cb;

private:
    void HandleRead()
    {
        int clientfd = _listensocket.Accept();
        if (clientfd < 0)
        {
            LOG(ERROR, "get a unless sockfd = %d\n", clientfd);
            return;
        }
        if (_accept_cb)
        {
            _accept_cb(clientfd);
        }
    }
    int GetListenSocketFd(uint16_t port)
    {
        _listensocket.CreateServerConnect(port);
        return _listensocket.Fd();
    }

public:
    Accepter(EventLoop *loop, uint16_t port)
        : _loop(loop),
          _accepter_channel(loop, GetListenSocketFd(port))
    {
        _accepter_channel.SetReadEventHandleCallBack(std::bind(&Accepter::HandleRead, this));
    }
    ~Accepter()
    {
    }
    void SetAcceptCallBack(const AccepterCallBack &accept_cb)
    {
        _accept_cb = accept_cb;
    }
    void Listen()
    {
        _accepter_channel.EnableReadEventMonitoring();
    }
};

class TcpServer
{
private:
    uint64_t _next_id; // 这是一个自动增长的连接ID，
    int _port;
    int _timeout;                                       // 这是非活跃连接的统计时间---多长时间无通信就是非活跃连接
    bool _enable_inactive_release;                      // 是否启动了非活跃连接超时销毁的判断标志
    EventLoop _baseloop;                                // 这是主线程的EventLoop对象，负责监听事件的处理
    Accepter _acceptor;                                 // 这是监听套接字的管理对象
    LoopThreadPool _pool;                               // 这是从属EventLoop线程池
    std::unordered_map<uint64_t, ConnectionPtr> _conns; // 保存管理所有连接对应的shared_ptr对象

    using ConnectedCallback = std::function<void(const ConnectionPtr &)>;
    using MessageCallback = std::function<void(const ConnectionPtr &, Buffer *)>;
    using ClosedCallback = std::function<void(const ConnectionPtr &)>;
    using AnyEventCallback = std::function<void(const ConnectionPtr &)>;
    using Functor = std::function<void()>;
    ConnectedCallback _connected_callback;
    MessageCallback _message_callback;
    ClosedCallback _closed_callback;
    AnyEventCallback _event_callback;

private:
    void RunAfterInLoop(const Functor &task, int delay)
    {
        _next_id++;
        _baseloop.PushTaskInTimer(_next_id, delay, task);
    }
    // 为新连接构造一个Connection进行管理
    void NewConnection(int fd)
    {
        _next_id++;
        ConnectionPtr conn(new Connection(_pool.DistrEventLoop(), _next_id, fd));
        conn->SetOnMessageCallBack(_message_callback);
        conn->SetCloseCallBack(_closed_callback);
        conn->SetConnectedCallBack(_connected_callback);
        conn->SetAnyEventCallBack(_event_callback);
        conn->SetServerCloseCallBack(std::bind(&TcpServer::RemoveConnection, this, std::placeholders::_1));
        if (_enable_inactive_release)
            conn->EnableInactiveRelease(_timeout); // 启动非活跃超时销毁
        conn->ConfigAndStartRead();                // 就绪初始化
        _conns.insert(std::make_pair(_next_id, conn));
    }
    void RemoveConnectionInLoop(const ConnectionPtr &conn)
    {
        int id = conn->Id();
        auto it = _conns.find(id);
        if (it != _conns.end())
        {
            _conns.erase(it);
        }
    }
    // 从管理Connection的_conns中移除连接信息
    void RemoveConnection(const ConnectionPtr &conn)
    {
        _baseloop.RunInLoop(std::bind(&TcpServer::RemoveConnectionInLoop, this, conn));
    }

public:
    TcpServer(int port) : _port(port),
                          _next_id(0),
                          _enable_inactive_release(false),
                          _acceptor(&_baseloop, port),
                          _pool(&_baseloop)
    {
        _acceptor.SetAcceptCallBack(std::bind(&TcpServer::NewConnection, this, std::placeholders::_1));
        _acceptor.Listen(); // 将监听套接字挂到baseloop上
    }
    void SetThreadCount(int count)
    {
        return _pool.SetThreadCount(count);
    }
    void SetConnectedCallback(const ConnectedCallback &cb)
    {
        _connected_callback = cb;
    }
    void SetMessageCallback(const MessageCallback &cb)
    {
        _message_callback = cb;
    }
    void SetClosedCallback(const ClosedCallback &cb)
    {
        _closed_callback = cb;
    }
    void SetAnyEventCallback(const AnyEventCallback &cb)
    {
        _event_callback = cb;
    }
    void EnableInactiveRelease(int timeout)
    {
        _timeout = timeout;
        _enable_inactive_release = true;
    }
    // 用于添加一个定时任务
    void RunAfter(const Functor &task, int delay)
    {
        _baseloop.RunInLoop(std::bind(&TcpServer::RunAfterInLoop, this, task, delay));
    }
    void Start()
    {
        _pool.Create();
        _baseloop.Start();
    }
};

void Channel::Remove()
{
    _eventloop->RemoveEvents(this);
}
void Channel::Modify()
{
    _eventloop->UpdateEvents(this);
}
// 判断描述符是否有效
bool Channel::IsEffective()
{
    return _eventloop->IsExistsToFd(_sockfd);
}
void TimeWheel::DeleteTaskObjInTimeWheel(uint64_t id)
{
    return _loop->RunInLoop(std::bind(&TimeWheel::RemoveTaskInTimeWheel, this, id));
}
void TimeWheel::AddTimerTask(uint64_t id, uint32_t timeout, const timeTask_t &task_cb)
{
    _loop->RunInLoop(std::bind(&TimeWheel::AddTimeTaskToLoop, this, id, timeout, task_cb));
}
void TimeWheel::FlushTaskTime(uint64_t id)
{
    _loop->RunInLoop(std::bind(&TimeWheel::FlushTaskTimeToLoop, this, id));
}
void TimeWheel::CancelTask(uint64_t id)
{
    return _loop->RunInLoop(std::bind(&TimeWheel::CancelTimeTaskToLoop, this, id));
}
class NetWork
{
public:
    NetWork()
    {
        signal(SIGPIPE, SIG_IGN);
    }
};
static NetWork nw;