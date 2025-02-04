// #pragma once
#include <mutex>
#include <iostream>
#include <string>
#include <ctime>
#include <memory>
#include <cstdio>
#include <fstream>
#include <cstdarg>
namespace Mudo
{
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
    static const int SIZE = 1024;
    static std::string defaultFileName = "./log.txt";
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

    private:
        std::string GetCurTime()
        {
            char timeBuffer[SIZE];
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
            // 过滤逻辑 --TODO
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
        Log(const std::string logfile = defaultFileName) : _logfile(defaultFileName), _type(LOGTOSCREEN)
        {
        }
        ~Log()
        {
        }
        void ModifyType(int type)
        {
            _type = type;
        }
        void LogMessage(int level, std::string filename, int filenumber, const char *format, ...)
        {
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
}