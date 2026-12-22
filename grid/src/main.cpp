#include "PWEngine/log.hpp"
#include "PWEngineBackend/audio.hpp"
#include "PWEngineBackend/gpu.hpp"
#include "PWEngineBackend/window.hpp"
#include "stdio.h"

class GridMainWindow : PWEngine::Window::Window
{
    GridMainWindow(
        PWEngine::Window::WindowManager* manager,
        PWEngine::GPU::GPUInstance gpu_instance,
        PWEngine::Audio::AudioInstance audio_instance
    ) : PWEngine::Window::Window(manager)
    {

    }
};

int main()
{
    PWEngine::LogSystem log(true);

    PWEngine::GPU::GPUInstanceInfo instance_info = {
        false, "Shot Game", {1, 0, 0}
    };
    PWEngine::GPU::GPUInstance gpu_instance(nullptr, instance_info);
    PWEngine::Audio::AudioInstance audio_instance(&log);

    PWEngine::Window::WindowManager window_manager(&log);
    
    auto process = std::make_unique<GridMainWindow>(&window_manager, &gpu_instance, &audio_instance);
    process->setWindowTitle("Shot Game Window");
    process->setWindowResolution({1280, 720});

    window_manager.createWindowProcess("main", std::move(process));

    window_manager.launchWindowProcess("main");
    while (!window_manager.isExit()) 
    {
        window_manager.update();
    }
    exit(0);
}