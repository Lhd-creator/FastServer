#pragma once
#include <iostream>
#include <string>
#include <functional>
#include <fstream>
#include <regex>
#include <unordered_map>
#include <ctime>
#include <fstream>
#include <mutex>
#include <cstdarg>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pthread.h>
#include <unistd.h>
#include "Buffer.hpp"
#define _SCREEN_TYPE_ 1
#define _FILE_TYPE 2
#define SPACE ' '
#define SPACE_STR " "
#define DEBUG 1
#define INFO 2
#define WARNING 3
#define ERROR 4
#define FATAL 5
namespace HttpLib
{
    // 日志
    const std::string DEFAULTSTR = "Log.txt";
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
                   logmsg._level.c_str(), logmsg._pid, logmsg._filename.c_str(), logmsg._filenumber, logmsg._curr_time.c_str(), logmsg._logmessage.c_str());
        }
        void LogMsgToFile(const Logmessage &logmsg)
        {
            char buf_info[2048] = "\0";
            snprintf(buf_info, sizeof(buf_info), "[%s][%d][%s][%d][%s] %s",
                     logmsg._level.c_str(), logmsg._pid, logmsg._filename.c_str(), logmsg._filenumber, logmsg._curr_time.c_str(), logmsg._logmessage.c_str());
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
// 打开过滤器
#define EnabelFILTRATION()                          \
    do                                              \
    {                                               \
        Log::GetInstance()->EnableFiltration(true); \
    } while (0)
// 关闭过滤器
#define ClOSEFILTRATION                                \
    do                                                 \
    {                                                  \
        Log::GetInstance()->->EnableFiltration(false); \
    } while (0)
#define LOG(level, format, ...)                                                           \
    do                                                                                    \
    {                                                                                     \
        Log::GetInstance()->LogMessage(level, __FILE__, __LINE__, format, ##__VA_ARGS__); \
    } while (0)

#define LOGTOSCREEN(level, format, ...)                                                   \
    do                                                                                    \
    {                                                                                     \
        Log::GetInstance()->ModPrintFormat(_SCREEN_TYPE_);                                \
        Log::GetInstance()->LogMessage(level, __FILE__, __LINE__, format, ##__VA_ARGS__); \
    } while (0)

#define LOGTOFILE(level)                                \
    do                                                  \
    {                                                   \
        Log::GetInstance()->ModPrintFormat(_FILE_TYPE); \
    } while (0)

    // HTTP工具类
    class Util
    {
    private:
        // 判断是是字母或者数字字符
        static bool IsletterOrNumChar(char x)
        {
            if ((x >= 'A' && x <= 'Z') || (x >= 'a' && x <= 'z') || (x >= '0' && x <= '9'))
            {
                return true;
            }
            return false;
        }
        // 十六进制转十进制
        static char HexToi(char ch)
        {
            if (ch >= '0' && ch <= '9')
            {
                return ch - '0';
            }
            else if (ch == 'a' && ch <= 'z')
            {
                return ch - 'a' + 10;
            }
            else if (ch >= 'A' && ch <= 'Z')
            {
                return ch - 'A' + 10;
            }
            else
            {
                LOG(ERROR, "字符%c转十六进制失败!\n", ch);
            }
            return -1;
        }

    public:
        // 字符串分割
        static size_t Spilit(const std::string &str, const std::string &sep, std::vector<std::string> *array)
        {
            size_t pos = 0, beg = 0, size = str.size();
            while (beg < size)
            {
                pos = str.find(sep, beg);
                if (pos == std::string::npos)
                {
                    if (beg < size)
                    {
                        array->push_back(str.substr(beg, size - beg + 1));
                    }
                    break;
                }
                std::string sub = str.substr(beg, pos - beg);
                if (!sub.empty())
                {
                    array->push_back(sub);
                }
                beg = pos + 1;
            }
            return array->size();
        }
        // 读取文件内容
        static bool ReadFile(const std::string &filename, std::string *buff)
        {
            std::ifstream ifs(filename, std::ios::binary);
            if (!ifs.is_open())
            {
                LOG(ERROR, "读取文件%s失败!\n", filename.c_str());
                ifs.close();
                return false;
            }
            ifs.seekg(0, ifs.end);
            int length = ifs.tellg();
            ifs.seekg(0, ifs.beg);
            buff->resize(length + 1);
            ifs.read(&(*buff)[0], length);
            if (ifs.good() == false)
            {
                LOG(ERROR, "读取文件%s失败!\n", filename.c_str());
                ifs.close();
                return false;
            }
            ifs.close();
            return true;
        }
        // 向文件写入数据
        static bool WriteFile(const std::string &filename, const std::string &buff)
        {
            std::ofstream ofs(filename, std::ios::binary | std::ios::app);
            if (!ofs.is_open())
            {
                LOG(ERROR, "写入文件%s失败!\n", filename.c_str());
                ofs.close();
                return false;
            }
            ofs.write(buff.c_str(), buff.size());
            if (ofs.good() == false)
            {
                LOG(ERROR, "写入文件%s失败!\n", filename.c_str());
                ofs.close();
                return false;
            }
            ofs.close();
            return true;
        }

        // 编码URL--convert_space_to_plus是否开启空格转+号
        static std::string EncodeUrl(const std::string &request, bool convert_space_to_plus)
        {
            std::string resp;
            for (auto &ch : request)
            {
                if (ch == '.' || ch == '-' || ch == '_' || ch == '~' || IsletterOrNumChar(ch))
                {
                    // 不用转换的字符
                    resp += ch;
                    continue;
                }
                if (ch == SPACE && convert_space_to_plus)
                {
                    resp += '+';
                    continue;
                }
                std::string temp;
                temp.resize(4);
                sprintf(&temp[0], "%%%02X", ch);
                resp += temp;
            }
            return resp;
        }
        // 解码URL---十六进制转换回去
        static std::string DecodeUrl(const std::string &request, bool convert_space_to_plus)
        {
            std::string resp;
            for (int i = 0; i < request.size(); i++)
            {
                if (request[i] == '+' && convert_space_to_plus)
                {
                    resp += " ";
                }
                else if (request[i] == '%' && (i + 2 < request.size()))
                {
                    char v1 = HexToi(request[i + 1]);
                    char v2 = HexToi(request[i + 2]);
                    char res = v1 * 16 + v2;
                    resp += res;
                    i += 2;
                }
                else
                {
                    resp += request[i];
                }
            }
            return resp;
        }

        // 获取HTTP状态码/描述信息
        static std::string GetStatusDesc(int statu)
        {
            static std::unordered_map<int, std::string> status = {{100, "Continue"},
                                                                  {101, "Switching Protocol"},
                                                                  {102, "Processing"},
                                                                  {103, "Early Hints"},
                                                                  {200, "OK"},
                                                                  {201, "Created"},
                                                                  {202, "Accepted"},
                                                                  {203, "Non-Authoritative Information"},
                                                                  {204, "No Content"},
                                                                  {205, "Reset Content"},
                                                                  {206, "Partial Content"},
                                                                  {207, "Multi-Status"},
                                                                  {208, "Already Reported"},
                                                                  {226, "IM Used"},
                                                                  {300, "Multiple Choice"},
                                                                  {301, "Moved Permanently"},
                                                                  {302, "Found"},
                                                                  {303, "See Other"},
                                                                  {304, "Not Modified"},
                                                                  {305, "Use Proxy"},
                                                                  {306, "unused"},
                                                                  {307, "Temporary Redirect"},
                                                                  {308, "Permanent Redirect"},
                                                                  {400, "Bad Request"},
                                                                  {401, "Unauthorized"},
                                                                  {402, "Payment Required"},
                                                                  {403, "Forbidden"},
                                                                  {404, "Not Found"},
                                                                  {405, "Method Not Allowed"},
                                                                  {406, "Not Acceptable"},
                                                                  {407, "Proxy Authentication Required"},
                                                                  {408, "Request Timeout"},
                                                                  {409, "Conflict"},
                                                                  {410, "Gone"},
                                                                  {411, "Length Required"},
                                                                  {412, "Precondition Failed"},
                                                                  {413, "Payload Too Large"},
                                                                  {414, "URI Too Long"},
                                                                  {415, "Unsupported Media Type"},
                                                                  {416, "Range Not Satisfiable"},
                                                                  {417, "Expectation Failed"},
                                                                  {418, "I'm a teapot"},
                                                                  {421, "Misdirected Request"},
                                                                  {422, "Unprocessable Entity"},
                                                                  {423, "Locked"},
                                                                  {424, "Failed Dependency"},
                                                                  {425, "Too Early"},
                                                                  {426, "Upgrade Required"},
                                                                  {428, "Precondition Required"},
                                                                  {429, "Too Many Requests"},
                                                                  {431, "Request Header Fields Too Large"},
                                                                  {451, "Unavailable For Legal Reasons"},
                                                                  {501, "Not Implemented"},
                                                                  {502, "Bad Gateway"},
                                                                  {503, "Service Unavailable"},
                                                                  {504, "Gateway Timeout"},
                                                                  {505, "HTTP Version Not Supported"},
                                                                  {506, "Variant Also Negotiates"},
                                                                  {507, "Insufficient Storage"},
                                                                  {508, "Loop Detected"},
                                                                  {510, "Not Extended"},
                                                                  {511, "Network Authentication Required"}};
            auto pos = status.find(statu);
            return pos == status.end() ? "unknow" : pos->second;
        }
        // 根据文件后缀名获取Content-Type
        static std::string GetMimeExt(const std::string &filename)
        {
            static std::unordered_map<std::string, std::string> mime = {{".aac", "audio/aac"},
                                                                        {".abw", "application/x-abiword"},
                                                                        {".arc", "application/x-freearc"},
                                                                        {".avi", "video/x-msvideo"},
                                                                        {".azw", "application/vnd.amazon.ebook"},
                                                                        {".bin", "application/octet-stream"},
                                                                        {".bmp", "image/bmp"},
                                                                        {".bz", "application/x-bzip"},
                                                                        {".bz2", "application/x-bzip2"},
                                                                        {".csh", "application/x-csh"},
                                                                        {".css", "text/css"},
                                                                        {".csv", "text/csv"},
                                                                        {".doc", "application/msword"},
                                                                        {".docx", "application/vnd.openxmlformats-officedocument.wordprocessingml.document"},
                                                                        {".eot", "application/vnd.ms-fontobject"},
                                                                        {".epub", "application/epub+zip"},
                                                                        {".gif", "image/gif"},
                                                                        {".htm", "text/html"},
                                                                        {".html", "text/html"},
                                                                        {".ico", "image/vnd.microsoft.icon"},
                                                                        {".ics", "text/calendar"},
                                                                        {".jar", "application/java-archive"},
                                                                        {".jpeg", "image/jpeg"},
                                                                        {".jpg", "image/jpeg"},
                                                                        {".js", "text/javascript"},
                                                                        {".json", "application/json"},
                                                                        {".jsonld", "application/ld+json"},
                                                                        {".mid", "audio/midi"},
                                                                        {".midi", "audio/x-midi"},
                                                                        {".mjs", "text/javascript"},
                                                                        {".mp3", "audio/mpeg"},
                                                                        {".mpeg", "video/mpeg"},
                                                                        {".mpkg", "application/vnd.apple.installer+xml"},
                                                                        {".odp", "application/vnd.oasis.opendocument.presentation"},
                                                                        {".ods", "application/vnd.oasis.opendocument.spreadsheet"},
                                                                        {".odt", "application/vnd.oasis.opendocument.text"},
                                                                        {".oga", "audio/ogg"},
                                                                        {".ogv", "video/ogg"},
                                                                        {".ogx", "application/ogg"},
                                                                        {".otf", "font/otf"},
                                                                        {".png", "image/png"},
                                                                        {".pdf", "application/pdf"},
                                                                        {".ppt", "application/vnd.ms-powerpoint"},
                                                                        {".pptx", "application/vnd.openxmlformats-officedocument.presentationml.presentation"},
                                                                        {".rar", "application/x-rar-compressed"},
                                                                        {".rtf", "application/rtf"},
                                                                        {".sh", "application/x-sh"},
                                                                        {".svg", "image/svg+xml"},
                                                                        {".swf", "application/x-shockwave-flash"},
                                                                        {".tar", "application/x-tar"},
                                                                        {".tif", "image/tiff"},
                                                                        {".tiff", "image/tiff"},
                                                                        {".ttf", "font/ttf"},
                                                                        {".txt", "text/plain"},
                                                                        {".vsd", "application/vnd.visio"},
                                                                        {".wav", "audio/wav"},
                                                                        {".weba", "audio/webm"},
                                                                        {".webm", "video/webm"},
                                                                        {".webp", "image/webp"},
                                                                        {".woff", "font/woff"},
                                                                        {".woff2", "font/woff2"},
                                                                        {".xhtml", "application/xhtml+xml"},
                                                                        {".xls", "application/vnd.ms-excel"},
                                                                        {".xlsx", "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"},
                                                                        {".xml", "application/xml"},
                                                                        {".xul", "application/vnd.mozilla.xul+xml"},
                                                                        {".zip", "application/zip"},
                                                                        {".3gp", "video/3gpp"},
                                                                        {".3g2", "video/3gpp2"},
                                                                        {".7z", "application/x-7z-compressed"}};
            // 从后往前找
            auto pos = filename.find_last_of(".");
            if (pos == std::string::npos)
            {
                // 没有后缀，返回application/octet-stream--表示二进制信息
                return "application/octet-stream";
            }
            auto res = mime.find(filename.substr(pos));
            return res->second;
        }
        // 判断一个文件是否是目录
        static bool IsDir(const std::string &filename)
        {
            struct stat st;
            int n = ::stat(filename.c_str(), &st);
            if (n < 0)
            {
                LOG(ERROR, "LOG(ERROR,%s文件不存在!\n", filename.c_str());
                return false;
            }
            return S_ISDIR(st.st_mode);
        }
        // 判断一个文件是否是普通文件
        static bool IsNormalFile(const std::string &filename)
        {
            struct stat st;
            int n = ::stat(filename.c_str(), &st);
            if (n < 0)
            {
                LOG(ERROR, "LOG(ERROR,%s文件不存在!\n", filename.c_str());
                return false;
            }
            return S_ISREG(st.st_mode);
        }
        // HTTP资源路径的有效性判断
        static bool IsValidUrl(const std::string &url)
        {
            int count = 0;
            std::vector<std::string> arrays;
            Spilit(url, "/", &arrays);
            for (auto &str : arrays)
            {
                if (str == "..")
                {
                    count--;
                    if (count < 0)
                        return false;
                }
                else
                {
                    ++count;
                }
            }
            return true;
        }
    };

    // HTTP请求Request
    struct Request
    {
        // 请求方法
        std::string _method;
        // 资源路径--URL
        std::string _url;
        // 协议版本
        std::string _version;
        // 请求正文
        std::string _body;
        // 正则表达式提取的资源路径的结果集
        std::smatch _matches;
        // HTTP请求头部kv值
        std::unordered_map<std::string, std::string> _headers;
        // HTTP请求查询的字符串
        std::unordered_map<std::string, std::string> _search_params;
        // 设置头部字段
        void SetHeader(const std::string &key, const std::string &value)
        {
            _headers.insert(std::make_pair(key, value));
        }
        // 是否存在某个头部字段
        std::pair<bool, std::unordered_map<std::string, std::string>::iterator> HasHeader(const std::string &key)
        {
            auto pos = _headers.find(key);
            if (pos == _headers.end())
                return std::make_pair(false, pos);
            return std::make_pair(true, pos);
        }
        // 返回一个头部字段的value;
        std::string GetHeader(const std::string &key)
        {
            auto iter = HasHeader(key);
            if (iter.first == true)
            {
                return (iter.second)->second;
            }
            else
            {
                // 返回空串
                return "";
            }
        }
        // 设置查询字符串集合
        void SetParams(const std::string &key, const std::string &value)
        {
            _search_params.insert(std::make_pair(key, value));
        }
        // 判断是否有某个指定的查询字符串
        std::pair<bool, std::unordered_map<std::string, std::string>::iterator> HasParam(const std::string &key)
        {
            auto pos = _search_params.find(key);
            if (pos != _search_params.end())
            {
                return std::make_pair(true, pos);
            }
            return std::make_pair(false, pos);
        }
        // 获取查询url的参数
        std::string GetParam(const std::string &key)
        {
            auto iter = HasParam(key);
            if (iter.first == true)
            {
                return (iter.second)->second;
            }
            else
            {
                // 返回空串
                return "";
            }
        }
        // 获取HTTP请求的正文长度
        size_t GetBodyLength()
        {
            std::string res = GetHeader("Connent-Length");
            if (res.empty())
                return 0;
            return std::stoi(res);
        }
        // 判断是否是长连接
        bool IsKeepConnection()
        {
            std::string res = GetHeader("Connection");
            if (res == "keep-alive" || res == "Keep-Alive")
                return true;
            return false;
        }
        // 重置请求字段
        void ReSet()
        {
            _method.clear();
            _url.clear();
            _version.clear();
            _body.clear();
            std::smatch temp;
            _matches.swap(temp);
            _headers.clear();
        }
    };

    // HTTP响应
    struct Respence
    {
        // HTTP响应状态码
        int _status;
        // 是否开启重定向
        bool _redirect_flag;
        // 重定向后的url
        std::string _redirect_url;
        // HTTP响应正文
        std::string _body;
        // 头部字段
        std::unordered_map<std::string, std::string> _headers;
        Respence(int status = 200) : _status(status), _redirect_flag(false)
        {
        }
        ~Respence()
        {
        }
        // 重置字段信息
        void Reset()
        {
            _status = 0;
            _redirect_flag = false;
            _redirect_url.clear();
            _body.clear();
            _headers.clear();
        }
        // 新增头部字段信息
        void SetHeader(const std::string &key, const std::string &values)
        {
            _headers.insert(std::make_pair(key, values));
        }
        // 判断某个头部字段是否存在
        std::pair<bool, std::unordered_map<std::string, std::string>::iterator> HasHeader(const std::string &key)
        {
            auto pos = _headers.find(key);
            if (pos == _headers.end())
            {
                return std::make_pair(false, pos);
            }
            return std::make_pair(true, pos);
        }
        // 获取指定头部字段的信息
        std::string GetHeader(const std::string &key)
        {
            auto iter = HasHeader(key);
            return (iter.first) == true ? (iter.second)->second : "";
        }
        // 设置body字段,并添加正文类型
        void SetConntent(const std::string &body, const std::string &type)
        {
            _body = body;
            SetHeader("Content-Type", type);
        }
        // 设置重定向url
        void SetRedirectUrl(const std::string &new_url, int status = 302)
        {
            _redirect_flag = true;
            _status = status;
            _redirect_url = new_url;
        }
        // 判断是否是长连接
        bool IsKeepConnection()
        {
            std::string res = GetHeader("Connection");
            if (res == "keep-alive" || res == "Keep-Alive")
            {
                return true;
            }
            return false;
        }
    };
#define MAX_LINE_SIZE 8192
    // HTTP--Conntext模块--状态机
    enum class Contxt_Status
    {
        RECV_HTTP_ERROR,
        RECV_HTTP_LINE,
        RECV_HTTP_HEAD,
        RECV_HTTP_BOFY,
        RECV_HTTP_OVER
    };
    class HttpContext
    {
    private:
        // 响应状态码
        int _http_statu;
        // 解析状态
        Contxt_Status _recv_statu;
        // 存放解析完毕的HTTP请求
        Request _request;

    private:
        // 接收Http请求行
        bool RecvHttpLine(Buffer *buff)
        {
            std::string line = buff->GetLine();
            if (line.size() == 0)
            {
                // 1.缓冲区一行数据太长
                if (buff->ReadAbleSize() > MAX_LINE_SIZE)
                {
                    _recv_statu = Contxt_Status::RECV_HTTP_ERROR;
                    /*--url is too long*/
                    _http_statu = 414;
                    LOG(DEBUG, "缓冲区中一行的数据过长!\n");
                    return false;
                }
                LOG(DEBUG, "缓冲区中的数据不足一行!\n");
                return true;
            }
            return ParseHttpLine(line);
        }
        // 解析Http请求行
        bool ParseHttpLine(const std::string &line)
        {
            // GET WWWRoot/index.html HTTP/1.1 \r\n
            std::smatch matches;
            std::regex e("(GET|HEAD|POST|PUT|DELETE) ([^?]*)(?:\\?(.*))? (HTTP/1\\.[01])(?:\n|\r\n)?", std::regex::icase);
            bool ret = std::regex_match(line, matches, e);
            if (ret == false)
            {
                _recv_statu = Contxt_Status::RECV_HTTP_ERROR;
                _http_statu = 400;
                return false;
            }
            _request._method = matches[1];
            _request._url = matches[2];
            //matches[3]中是查询字符串
            _request._version = matches[4];
            

        }
        // 接收Http头部信息
        bool RecvHttpHeader();
        // 解析Http请求行
        bool ParseHttpHeader();
        // 接收Http正文
        bool RecvHttpBody();
        // 解析Http正文
        bool ParseHttpBody();

    public:
        // 获取解析状态
        Contxt_Status RecvStatu()
        {
            return _recv_statu;
        }
        // 获取响应状态码
        int RespStatuCode()
        {
            return _http_statu;
        }
        // 负责转发所有的HTTP解析接口
        bool RecvAndParseHttpRequest();
    };
}
