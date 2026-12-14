# My Triangle
Any computer graphic tutorials will teach you how to draw a triangle.
[Triangle](../../../assets/2_1_1_triangle.png)
And different Graphic API use different line.
| API | Vulkan | DX12 | Metal | OpenGL | WebGPU |
|:---:|:---:|:---:|:---:|:---:|:---:|
| lines | 520 | 500 | 280 | 110 | 180 |
Yes. It is look crazy. But don't worry. PWEngine::GPU is more easy than them.
```C++
#include "PWEngine/math.hpp"
#include "PWEngineCore/backend/app.hpp"
#include "PWEngineCore/backend/gpu.hpp"
#include "PWEngineCore/backend/window.hpp"
#include <memory>

static const std::string vertex_shader = R"(
#version 450
layout(location = 0) out vec3 color;

void main() {
    if (gl_VertexIndex == 1) {
        gl_Position = vec4(0, -0.5, 0, 1);
        color = vec3(1, 0, 0);
    } else if (gl_VertexIndex == 2) {
        gl_Position = vec4(-0.5, 0, 0, 1);
        color = vec3(0, 1, 0);
    } else {
        gl_Position = vec4(0.5, 0, 0, 1);
        color = vec3(0, 0, 1);
    }
}
)";

static const std::string fragment_shader = R"(
#version 450
layout(location = 0) in vec3 color;

layout(location = 0) out vec4 out_color;

void main() {
    out_color = vec4(color, 1.0);
}
)";

struct MyWindowProcess : public PWEngine::App::WindowProcess
{
private:
    std::unique_ptr<PWEngine::GPU::RenderPipeline> pipeline;
public:
    MyWindowProcess(
        PWEngine::Window::WindowManager* manager, PWEngine::GPU::GPUInstance* p_instance) : 
        PWEngine::App::WindowProcess(manager, p_instance, 3)
    {
        PWEngine::GPU::RenderPipelineInfo info {
            .vertex_shader_code = PWEngine::GPU::compilerShader(vertex_shader, PWEngine::GPU::ShaderType::Vertex, "main").value(),
            .fragment_shader_code = PWEngine::GPU::compilerShader(fragment_shader, PWEngine::GPU::ShaderType::Fragment, "main").value(),
            .vertex_binding = {},
            .vertex_formats = {},
            .binding_layout = {},
            .push_constant_layout = {},
            .topology = PWEngine::GPU::RenderPipelineInfo::VertexTopology::Triangle_List,
            .cull_mode = PWEngine::GPU::RenderPipelineInfo::CullMode::None,
            .color_blend = {},
            .depth_stencil = {}
        };
        this->pipeline = std::make_unique<PWEngine::GPU::RenderPipeline>(p_instance, info);
    }

    bool process(PWEngine::GPU::RenderResult* result, double delta) override 
    {
        this->updateInput();
        if (this->current_input != nullptr && this->current_input->is_window_should_close) return true; 
        this->beginCommand();
            this->setScissor({0, 0}, result->image_size);
            this->setViewPort({0, 0}, result->image_size, {0, 1});
            this->bindPipeline(this->pipeline.get());
            this->beginRendering(result, PWEngine::Vec4{0, 0, 0, 0}, false);
                this->draw({0, 3}, {0, 1});
            this->endRendering(result);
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
```
