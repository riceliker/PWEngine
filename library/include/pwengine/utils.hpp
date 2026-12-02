// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 riceliker and all contributors
#pragma once

#include <condition_variable>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <string>
#include <thread>
#include <filesystem>
#include <unordered_map>


namespace PWEngine
{
    template<typename E>
    struct BitFlags
    {
        using U = std::underlying_type_t<E>;
        U value{};

        constexpr BitFlags() = default;
        constexpr BitFlags(E e) : value(static_cast<U>(e)) {}

        constexpr bool test(E e) const
        {
            return (value & static_cast<U>(e)) != 0;
        }
        constexpr bool none() const { return value == 0; }
        constexpr bool any() const { return value != 0; }

        constexpr bool operator==(const BitFlags& other) const = default;
        constexpr bool operator!=(const BitFlags& other) const = default;

        constexpr BitFlags operator|(BitFlags other) const
        {
            return BitFlags<E>{static_cast<E>(value | other.value)};
        }
        BitFlags& operator|=(BitFlags other)
        {
            value |= other.value;
            return *this;
        }
    };
    template<typename V>
    struct DupDictionary
    {
        std::unordered_map<V*, std::unique_ptr<V>> objects;
        std::unordered_map<std::string, V*> find_map;
        std::unordered_map<V*, std::string> find_back_map;
        V* insert(std::string name, std::unique_ptr<V> object)
        {
            V* ptr = object.get();
            
            auto name_iter = this->find_map.find(name);
            if (name_iter != this->find_map.end()) {
                V* old_ptr = name_iter->second;
                this->find_map.erase(name);
                this->find_back_map.erase(old_ptr);
                this->objects.erase(old_ptr);
            }
            this->objects.insert({object.get(), std::move(object)});
            this->find_map.insert({name, ptr});
            this->find_back_map.insert({ptr, name});

            return ptr;
        }
        std::optional<V*> find(std::string name)
        {
            auto iter = this->find_map.find(name);
            if (iter == this->find_map.end()) 
                return std::nullopt;
            else
                return iter->second;
        }
        void erase(V* ptr)
        {
            auto iter = this->objects.find(ptr);
            if (iter != this->objects.end()) {
                V* old_ptr = iter->second.get();
                auto name = this->find_back_map.find(old_ptr);
                this->find_map.erase(name->second);
                this->find_back_map.erase(old_ptr);
                this->objects.erase(old_ptr);
            }
        }
        void erase(std::string name)
        {
            auto iter = this->find_map.find(name);
            if (iter != this->find_map.end()) {
                V* old_ptr = iter->second;
                this->find_map.erase(name);
                this->find_back_map.erase(old_ptr);
                this->objects.erase(old_ptr);
            }
        }
    };
    /* Log System

    */
    enum class LogType
    {
        Info, Warn, Error, Debug
    };
    enum class LogFrom
    {
        Debug, Vulkan, App, Tensor, Audio, File
    };
    struct LogInfo
    {
        std::string message;
        LogType type;
        LogFrom from;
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
        void send(LogType type, LogFrom from, std::string message);
        friend void LogLoop(LogSystem* ptr);
    };
    inline void sendLog(LogSystem* ptr, LogType type, LogFrom from, std::string message)
    {
        if (ptr == nullptr) {
            if (type == LogType::Error) {
                printf("%s", message.c_str());
            }   
        }
        else 
            ptr->send(type, from, message);
    }
    
    namespace Config
    {
        class ConfigFile
        {
        private:
            struct KeyHash {size_t operator()(std::array<char, 64> buf) const noexcept;};
            struct KeyEqual {bool operator()(const std::array<char, 64>& a, const std::array<char, 64>& b) const noexcept;};
            bool read_failed = false;
            std::filesystem::path file_path;
            std::unordered_map<std::array<char, 64>, std::array<char, 256>, KeyHash, KeyEqual> kv;
            std::vector<std::array<char, 64>> ks;
            LogSystem* log;
            ConfigFile(){};
            ConfigFile(std::string config_file_path, LogSystem* log);
            ~ConfigFile();
        public:
            void write();
            std::optional<std::string> get(std::string key);
            void set(std::string key, std::string value);
        };
    }
    
}