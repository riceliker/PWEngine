#include "PWEngineCore/backend/window.hpp"
#include "PWEngineFile/tga.hpp"
#include "PWEngine/format.hpp"
#include "scene.hpp"
#include "hud.hpp"

#include "PWEngineCore/backend/audio.hpp"
#include "PWEngineCore/backend/gpu.hpp"
#include "PWEngine/math.hpp"
#include "PWEngineFile/wav.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <vector>


struct MyTask : public PWEngine::App::WindowContext
{
    std::unique_ptr<ScenePipeline> scene_pipeline;
    std::unique_ptr<HUDPipeline> hud_pipeline;
    std::unique_ptr<PWEngine::Audio::AudioContext> audio_context;
    std::unique_ptr<PWEngine::Audio::AudioBuffer> audio_buffer;
    std::unique_ptr<PWEngine::Format::Audio> music;
    std::unique_ptr<PWEngine::Audio::AudioSource> source;
    bool is_on_play = false;
    std::unique_ptr<PWEngine::UpAndDown> box;

    MyTask(PWEngine::Window::WindowManager* manager, PWEngine::GPU::GPUInstance* instance, PWEngine::Audio::AudioInstance* audio_instance) : PWEngine::App::WindowContext(manager, instance, 3)
    {
        this->box = std::make_unique<PWEngine::UpAndDown>(3, 0);
        this->scene_pipeline = std::make_unique<ScenePipeline>(instance);
        this->hud_pipeline = std::make_unique<HUDPipeline>(instance);
        PWEngine::Audio::AudioContextInfo audio_info = {
            44100, 60, false
        };

        this->audio_context = std::make_unique<PWEngine::Audio::AudioContext>(audio_instance, audio_info);
        this->audio_context->p_instance->currentContext(this->audio_context.get());

        this->audio_buffer = std::make_unique<PWEngine::Audio::AudioBuffer>(audio_instance);
        auto [_music, err_code] = PWEngine::WAV::load("./assets/public/game_music.wav");
        this->music = std::move(_music);
        PWEngine::sendLog(this->p_instance->log, PWEngine::LogType::Debug, std::format("Open obj file: Path:{}, Result: {}", "./assets/game_music.wav", static_cast<uint8_t>(err_code)));
        this->audio_buffer->load(music.get());
        this->source = std::make_unique<PWEngine::Audio::AudioSource>(this->audio_context.get());
    }

    bool process(PWEngine::GPU::RenderResult* result, double delta) override
    {  
        this->updateInput();
        if (this->currect_input != nullptr && this->currect_input->is_window_should_close) return true; 
        source->playInLoop(this->audio_buffer.get(), 0.5);

        if (this->currect_input != nullptr) this->scene_pipeline->camera->updateCamera(this, result);
        /* mesh */

        std::vector<PWEngine::Mat4> mats = {
            PWEngine::transform({0, 0, 0}, {1, 1, 1}, PWEngine::euler2quat({0, 0, 0})),
            PWEngine::transform({2, 0, 0}, {1, 1, 1}, PWEngine::euler2quat({0, 0, 90})),
        };

        this->scene_pipeline->model_mesh->setData(&mats);

        std::vector<PWEngine::Mat4> ground_mats = {
            PWEngine::transform({0, 0, -0.02}, {10, 10, 0.02}, PWEngine::euler2quat({0, 0, 0})),
            PWEngine::transform({0, 0, box->update(delta)}, {0.2, 0.2, 0.2}, PWEngine::euler2quat({0, 0, 0})),
        };
        
        this->scene_pipeline->ground->setData(&ground_mats);
        
        this->beginCommand();
            this->setScissor({0, 0}, result->image_size);
            this->setViewPort({0, 0}, result->image_size, {0, 1});

            this->bindPipeline(this->scene_pipeline->pipeline.get());
            this->beginRendering(result, PWEngine::Vec4<float>{0.52, 0.62, 0.65, 1}, true);
                this->bindDescriptor(this->scene_pipeline->pipeline.get(), {
                    this->scene_pipeline->camera->binding.get(), 
                    this->scene_pipeline->ground->binding.get()
                });
                this->bindVertices({this->scene_pipeline->ground->vertex_buffer.get()}, {0});
                this->bindIndexs(this->scene_pipeline->ground->index_buffer.get(), PWEngine::GPU::InputUintType::u32);
                this->draw({0, this->scene_pipeline->ground->vertex_count}, {0, ground_mats.size()});
            
                this->bindDescriptor(this->scene_pipeline->pipeline.get(), {
                    this->scene_pipeline->camera->binding.get(),
                    this->scene_pipeline->model_mesh->binding.get()
                });
                this->bindVertices({this->scene_pipeline->model_mesh->vertex_buffer.get()}, {0});
                this->bindIndexs(this->scene_pipeline->model_mesh->index_buffer.get(), PWEngine::GPU::InputUintType::u32);
                this->draw({0, this->scene_pipeline->model_mesh->vertex_count}, {0, mats.size()});
        
            this->endRendering(result);
            
            if (this->currect_input != nullptr && this->currect_input->curr_key[static_cast<uint16_t>(PWEngine::Window::Key::K_R)]) {
                this->bindPipeline(this->hud_pipeline->pipeline.get());
                this->beginRendering(result, std::nullopt, false);
                    this->bindDescriptor(this->hud_pipeline->pipeline.get(), {
                        this->hud_pipeline->binding.get()
                    });
                    this->bindVertices({this->hud_pipeline->vertex_buffer.get()}, {0});
                    this->draw({0, 6}, {0, 1});
                this->endRendering(result);  
            }
        this->endCommand();
        return false;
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
    
    auto process = std::make_unique<MyTask>(&window_manager, &gpu_instance, &audio_instance);
    process->setWindowTitle("Shot Game Window");
    auto [image, err] = PWEngine::TGA::load("./assets/icon.tga");
    process->setWindowIcon(image.get());
    process->setWindowResolution({1280, 720});

    window_manager.createWindowProcess("main", std::move(process));

    window_manager.launchWindowProcess("main");
    while (!window_manager.isExit()) 
    {
        window_manager.update();
    }
    exit(0);
}