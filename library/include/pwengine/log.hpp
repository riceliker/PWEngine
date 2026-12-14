// SPDX-License-Identifier: MIT
// Copyright (C) 2026 riceliker
/*
MIT License 

Copyright (c) 2026 riceliker

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#pragma once
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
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
    
    inline LogSystem::LogSystem(bool is_create_file) : is_create_file(is_create_file)
    {
        std::thread loop_thread([](LogSystem* ptr){
            std::ofstream log_file("PWEngine.log");
            while (!ptr->is_stop.load())
            {
                std::unique_lock<std::mutex> lock(ptr->mutex);
                ptr->cv.wait_for(
                    lock,
                    std::chrono::milliseconds(16),
                    [ptr]() { return ptr->is_stop.load() || !ptr->queue.empty(); });
                if (ptr->is_stop.load())
                    break;
                if (ptr->queue.empty())
                    continue;
                LogInfo message = ptr->queue.front();
                ptr->queue.pop();

                std::string color;
                std::string type;
                switch (message.type)
                {
                case LogType::Info:
                    color = "\033[32m";
                    type = "Info";
                    break;
                case LogType::Warn:
                    color = "\033[33m";
                    type = "Warn";
                    break;
                case LogType::Error:
                    color = "\033[31m";
                    type = "Error";
                    break;
                case LogType::Debug:
                    color = "\033[35m";
                    type = "Debug";
                    break;
                }
                std::time_t now_time = std::time(nullptr);
                auto time = std::localtime(&now_time);
                std::string text = "[" + std::to_string(time->tm_hour) + ":" +
                                std::to_string(time->tm_min) + ":" +
                                std::to_string(time->tm_sec) + "]" + message.message;
                std::string color_text = color + text + "\033[0m";
                printf("%s\n", color_text.c_str());
                if (ptr->is_create_file)
                {
                    log_file << "<" << type << ">" << text << std::endl;
                }
                if (message.type == LogType::Error)
                {
                    exit(-1);
                }
            }
            log_file.close();
        }, this);
        this->loop_thread = std::move(loop_thread);
    }

    inline LogSystem::~LogSystem()
    {
        this->is_stop = true;
        this->cv.notify_all();
        if (this->loop_thread.joinable())
        {
            this->loop_thread.join();
        }
    }

    inline void LogSystem::send(LogType type, std::string message)
    {
        LogInfo info{};
        info.type = type;
        info.message = message;
        {
            std::lock_guard<std::mutex> lock(this->mutex);
            this->queue.push(info);
        }
        cv.notify_one();
    }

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