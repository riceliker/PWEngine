#include "app.hpp"
#include "file/tga.hpp"
#include "file/easyfont.hpp"
#include "gpu.hpp"
#include "utils.hpp"
#include "file/wav.hpp"

#include <cstddef>
#include <cstring>
#include <memory>

class MyScene : public PWEngine::App::Scene
{
public:
    MyScene(PWEngine::App::AppTask* task) : Scene(task)
    {
        
    }

    void ready() override
    {
        auto image = std::make_unique<PWEngine::App::GUITexture>(this->gui_layer.get());
        // auto [_image, image_err] = PWEngine::Tga::TgaFile("./assets/icon.tga");
        auto _image = PWEngine::File::createTextChar({255, 0, 0, 255}, 'a');
        image->setImage(_image.get());
        auto image_ptr = image.get();
        this->gui_layer->texture_dict->insert("a", std::move(image));
        auto gui = std::make_unique<PWEngine::App::GUIObject>(this->gui_layer.get());
        gui->setTransform({0, 0}, {0.10, 0.16});
        gui->z_index = 1;
        gui->is_visible = true;
        gui->setTexture(image_ptr);
        this->gui_layer->gui_dict->insert("a", std::move(gui));
    }
    std::string process(double delta) override
    {
        return "";
    }
    void destroy() override
    {

    }
    ~MyScene()
    {

    }
};


int main()
{
    PWEngine::LogSystem log(true);

    PWEngine::GPU::GPUInstanceInfo instance_info = {
        true, "My App", {1, 0, 0}
    };
    PWEngine::GPU::GPUInstance gpu_instance(&log, instance_info);

    PWEngine::GPU::WindowInfo window_info = {
        {1280, 720}, 
        "App Test",
        true
    };

    PWEngine::Audio::AudioInstance audio_instance(&log);
    
    auto app_task = std::make_unique<PWEngine::App::AppTask>(&gpu_instance, window_info, &audio_instance);
    auto my_scene = std::make_unique<MyScene>(app_task.get());
    app_task->addScene("main", std::move(my_scene));
    auto main_task_id = gpu_instance.createWindowTask(std::move(app_task));

    gpu_instance.run(main_task_id);
}