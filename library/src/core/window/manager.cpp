#include "PWEngineCore/backend/window.hpp"
#include <format>
#include <memory>

namespace PWEngine::Window
{
    WindowManager::WindowManager(LogSystem* log)
    {
        this->p_log = log;
        this->input = std::make_unique<Input>();
    }

    WindowManager::~WindowManager()
    {
    }

    void WindowManager::createWindowProcess(std::string name, std::unique_ptr<WindowProcess> process)
    {
        this->windows_map.insert({name, std::move(process)});
    }

    void WindowManager::launchWindowProcess(std::string name)
    {
        auto result = this->windows_map.find(name);
        if (result == this->windows_map.end()) {
            sendLog(this->p_log, LogType::Warn, std::format("Can not find this task id:{}", name));
            return;
        }
        WindowProcess* process = result->second.get();
        this->focused_window = process;

        std::thread task_thread([this, process](){
            double delta = 0;
            while (!this->is_stop.load()) {
                auto start_time = std::chrono::high_resolution_clock::now();
                if (process->process(delta)) break;
                auto current_time = std::chrono::high_resolution_clock::now();
                delta = std::chrono::duration<float, std::chrono::seconds::period>(current_time - start_time).count();
            }
            this->live_window.fetch_sub(1);
        });
        task_thread.detach();
        this->live_window.fetch_add(1);
    }

    bool WindowManager::isExit()
    {
        return this->live_window.load() == 0;
    }

    void WindowManager::exit()
    {
        this->windows_map.clear();
        this->is_stop = true;
    }
}