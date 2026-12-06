#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

namespace PWEngine
{
    enum class LogType
    {
        Info, Warn, Error, Debug
    };
    struct LogInfo
    {
        std::string message;
        LogType type;
    };
    class LogSystem
    {
    private:
        bool is_create_file = false;
        std::queue<LogInfo> queue;
        mutable std::mutex mutex;
        std::condition_variable cv;
        std::atomic<bool> is_stop{false};
        std::thread loop_thread;
    public:
        LogSystem(bool is_create_file);
        ~LogSystem();
        bool getIsStop(){return this->is_stop.load();};
        void send(LogType type, std::string message);
        friend void LogLoop(LogSystem* ptr);
    };
    inline void sendLog(LogSystem* ptr, LogType type, std::string message)
    {
        if (ptr == nullptr) {
            if (type == LogType::Error) {
                printf("%s", message.c_str());
            }   
        }
        else 
            ptr->send(type, message);
    }  
}