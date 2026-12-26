#include "PWEngineFile/image.hpp"
#include "PWEngineFile/json.hpp"
#include "PWEngine/math.hpp"

#include "PWEngine/math.hpp"
#include "PWEngineBackend/app.hpp"
#include "PWEngineBackend/gpu.hpp"
#include "PWEngineBackend/window.hpp"
#include "PWEngineFrontend/FlexUI.hpp"
#include <memory>
#include <string>

static const std::string dom_json = R"(
    {
        "scale_base": [1600 , 800],
        "root": {
            "type": "container",
            "is_row": false,
            "visible": true,
            "nodes": [
                {
                    "type": "container",
                    "is_row": true,
                    "visible": false,
                    "nodes": [
                        {
                            "type": "rect",
                            "image": "#FFFFFFFF",
                            "size": [100, 100],
                            "visible": true,
                        },
                        {
                            "type": "rect",
                            "image": "#00FFFFFF",
                            "size": [100, 300],
                            "visible": true,
                        }
                    ]
                },
                {
                    "type": "container",
                    "is_row": true,
                    "visible": true,
                    "nodes": [
                        {
                            "type": "rect",
                            "image": "icon",
                            "size": [100, 100],
                            "visible": true,
                        },
                        {
                            "type": "rect",
                            "image": "#00FFFFFF",
                            "size": [100, 300],
                            "visible": true,
                        }
                    ]
                }
                
            ]
        }
    }
)";

PWEngine::FlexUI::UINode TestNode(PWEngine::FlexUI::CanvasScene* scene)
{
    PWEngine::FlexUI::UINode sub_box_1{};
    sub_box_1.image = "#FFFFFFFF";
    sub_box_1.size = {100, 100};
    PWEngine::FlexUI::UINode sub_box_2{};
    sub_box_2.image = "#FFFFFFFF";
    sub_box_2.size = {100, 200};
    PWEngine::FlexUI::UINode sub_box_3{};
    sub_box_3.image = "icon";
    sub_box_3.size = {100, 100};

    PWEngine::FlexUI::UINode container1{};
    container1.nodes.push_back(sub_box_1);
    container1.nodes.push_back(sub_box_2);
    container1.nodes.push_back(sub_box_3);

    PWEngine::FlexUI::UINode container2{};
    container2.nodes.push_back(sub_box_1);
    container2.nodes.push_back(sub_box_2);
    container2.nodes.push_back(sub_box_3);

    PWEngine::FlexUI::UINode root{};
    root.is_row = true;
    root.nodes.push_back(container1);
    root.nodes.push_back(container2);

    return root;
}

struct MyWindowProcess : public PWEngine::App::WindowProcess
{
private:
    std::unique_ptr<PWEngine::FlexUI::CanvasScene> flex;
    PWEngine::JSON::JsonAST ast;
public:
    MyWindowProcess(
        PWEngine::Window::WindowManager* manager, PWEngine::GPU::GPUInstance* p_instance) : 
        PWEngine::App::WindowProcess(manager, p_instance, 3)
    {
        this->flex = std::make_unique<PWEngine::FlexUI::CanvasScene>(this, PWEngine::Vec2{1600, 800});
        this->ast = PWEngine::JSON::JsonAST();
        ast.load(dom_json);
        std::string _ =  "";
        auto icon = PWEngine::Image::loadPNG("./assets/public/icon.png", _);
        this->flex->addImage("icon", icon.get());
        auto root = TestNode(this->flex.get());
        this->flex->root = root;
        this->flex->ready();
    }

    bool process(PWEngine::GPU::RenderResult* result, double delta) override 
    {
        this->updateInput();
        if (this->current_input != nullptr && this->current_input->is_window_should_close) return true; 
        this->beginCommand();
            this->setScissor({0, 0}, result->image_size);
            this->setViewPort({0, 0}, result->image_size, {0, 1});
            flex->render(result, PWEngine::Color{0, 0, 0, 0});
        this->endCommand();
        return false;
    }
};

int main() 
{
    PWEngine::LogSystem log(true);

    PWEngine::GPU::GPUInstanceInfo instance_info = {
        false, "Triangle", {1, 0, 0}
    };
    PWEngine::GPU::GPUInstance gpu_instance(nullptr, instance_info);

    PWEngine::Window::WindowManager window_manager(&log);
    
    auto process = std::make_unique<MyWindowProcess>(&window_manager, &gpu_instance);
    process->setWindowTitle("Triangle");
    process->setWindowResolution({1280, 720});

    window_manager.createWindowProcess("Triangle", std::move(process));

    window_manager.launchWindowProcess("Triangle");
    while (!window_manager.isExit()) {
        window_manager.update();
    }
    exit(0);
}