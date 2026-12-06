#include "pwengine/app.hpp"
#include "pwengine/gpu.hpp"
#include "pwengine/utils.hpp"

#include <format>
#include <memory>
#include <string>

namespace PWEngine::App 
{
    AppTask::AppTask(PWEngine::GPU::GPUInstance* gpu_instance, PWEngine::GPU::WindowInfo window_info, PWEngine::Audio::AudioInstance* audio_instance) : PWEngine::GPU::WindowTask(gpu_instance, window_info)
    {
        this->p_instance = gpu_instance;
        PWEngine::Audio::AudioContextInfo audio_info = {
            44100, 60, false
        };
        this->audio_context = std::make_unique<PWEngine::Audio::AudioContext>(audio_instance, audio_info);
        this->audio_context->p_instance->currentContext(this->audio_context.get());
    }

    void AppTask::addScene(std::string name, std::unique_ptr<Scene> scene)
    {
        this->scene_map.insert({name, std::move(scene)});
    }

    BitFlags<GPU::TaskProcessResultMask> AppTask::process(double delta)
    {
        bool is_no_change = false;
        if (this->next_scene == "") {
            this->next_scene = this->currect_scene->process(delta);
            is_no_change = true;
        } else {
            auto this_scene = this->next_scene;
            this->next_scene = "";
            if (this_scene == "exit") {
                this->currect_scene->destroy();
                sendLog(this->p_instance->log, LogType::Info, LogFrom::App, "End of AppTask.");
                return BitFlags<GPU::TaskProcessResultMask>() | GPU::TaskProcessResultMask::Exit;
            }

            auto scene_iter = this->scene_map.find(this_scene);
            if (scene_iter == this->scene_map.end()) {
                sendLog(this->p_instance->log, LogType::Error, LogFrom::App, std::format("Not found the scene name({})", this_scene));
                return BitFlags<GPU::TaskProcessResultMask>() | GPU::TaskProcessResultMask::Exit;
            }
            auto scene = scene_iter->second.get();
            scene->ready();
            this->currect_scene = scene;
        }   
        this->recordCommand([&](GPU::WindowRecordCommand* cmd){
            auto result_image = this->getResultImage();
            cmd->setScissor({0, 0}, this->m_window->getWindowSize());
            cmd->setViewPort({0, 0}, this->m_window->getWindowSize(), {0, 1});
            cmd->Rendering(result_image.get(), Vec4<float>{0, 0, 0, 0}, false, [](GPU::RenderingCommand* rendering){});

            if (is_no_change) {
                this->currect_scene->gui_layer->drawAll(cmd, result_image.get());
            }
            
        });

        return BitFlags<GPU::TaskProcessResultMask>();
    }
}