#pragma once
#include <iostream>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
namespace Mudo
{
    static const int initMemory = 1024;
    class Buffer
    {
    private:
        std::vector<char> _buffer;
        // 定义写入数据位置的指向
        uint64_t _writepos;
        // 定义读取数据的位置指向
        uint64_t _readpos;

    public:
        Buffer(uint64_t read = 0, uint64_t write = 0, int memory = initMemory)
            : _writepos(write), _readpos(read)
        {
            _buffer.reserve(memory);
        }
        void WriteToBuffer(const std::string &info)
        {
            // 先判断是否有足够的空间写入
            uint64_t remainMem = _buffer.capacity() - _writepos;
            if (remainMem < info.size() && (remainMem + _readpos >= info.size()))
            {
                // 将数据移动到开始位置
                _buffer.assign(_buffer.begin() + _readpos, _buffer.end());
                _readpos = 0;
            }
            _buffer.insert(_buffer.end(), info.begin(), info.end());
            _writepos = _buffer.size();
        }
        bool ReadeForBuffer(std::string *out)
        {
            if (_readpos == _writepos)
                return false;
            int size = _writepos - _readpos;
            std::string info(_buffer.begin() + _readpos, _buffer.begin() + _readpos + size);
            *out = info;
            _readpos = _writepos;
            return true;
        }
        uint64_t ReadableSize()
        {
            return _writepos - _readpos;
        }
        uint64_t size()
        {
            return _buffer.size();
        }
        std::string GetLineStr()
        {
            auto pos = std::find(_buffer.begin() + _readpos, _buffer.end(), '\n');
            if (pos == _buffer.end())
                return std::string();
            std::string res(_buffer.begin() + _readpos, pos+1);
            _readpos = pos - _buffer.begin() + 1;
            return res;
        }
    };
}