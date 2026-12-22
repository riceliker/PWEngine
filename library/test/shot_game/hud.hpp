#include "PWEngineBackend/gpu.hpp"
#include "PWEngineFile/image.hpp"
#include "PWEngineBackend/shader.hpp"
#include <cstddef>
#include <cstring>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <vector>

static const std::string hud_vertex_shader_code = R"(
    #version 450

    layout(location = 0) in vec2 in_position;
    layout(location = 1) in vec2 in_uv;

    layout(location = 0) out vec2 frag_uv;

    void main() {
        gl_Position = vec4(in_position, 0.0, 1.0);
        frag_uv = in_uv;
    }   
)";

static const std::string hud_fragment_shader_code = R"(
    #version 450

    layout(location = 0) in vec2 frag_uv;
    layout(location = 0) out vec4 out_color;

    layout(set = 0, binding = 0) uniform sampler2D texture_sampler;

    void main() {
       out_color = texture(texture_sampler, frag_uv);
    }
)";

struct MyVertex
{
    PWEngine::Vec2 position;
    PWEngine::Vec2 uv;
};

struct HUDPipeline
{
    PWEngine::GPU::GPUInstance* p_instance;

    std::unique_ptr<PWEngine::GPU::RenderPipeline> pipeline;
    std::unique_ptr<PWEngine::GPU::DescriptorLayout> layout;
    std::unique_ptr<PWEngine::GPU::DescriptorSet> binding;

    std::unique_ptr<PWEngine::GPU::GPULocalBuffer> vertex_buffer;
    std::unique_ptr<PWEngine::GPU::GPUBindingBuffer> uniform_buffer;
    std::unique_ptr<PWEngine::GPU::GPUImage> image;
    std::unique_ptr<PWEngine::GPU::GPUImageView> image_view;

    HUDPipeline(PWEngine::GPU::GPUInstance* instance)
    {
        this->p_instance = instance;
        std::vector<PWEngine::GPU::DescriptorInfo> uniform_binding_info = {
            {0, 1, PWEngine::GPU::ShaderType::Fragment, PWEngine::GPU::BindingType::image_sampler},
        };
        this->layout = std::make_unique<PWEngine::GPU::DescriptorLayout>(instance, uniform_binding_info);

        PWEngine::GPU::RenderPipelineInfo pipeline_info = {
            PWEngine::Shader::compilerShader(hud_vertex_shader_code, PWEngine::Shader::ShaderType::Vertex, "main").value(),
            PWEngine::Shader::compilerShader(hud_fragment_shader_code, PWEngine::Shader::ShaderType::Fragment, "main").value(),
            {{0,sizeof(MyVertex)}},
            {
                {0, 0, offsetof(MyVertex, position), PWEngine::GPU::VertexInput::Type::f32, PWEngine::GPU::VertexInput::Length::vec2},
                {0, 1, offsetof(MyVertex, uv), PWEngine::GPU::VertexInput::Type::f32, PWEngine::GPU::VertexInput::Length::vec2},
            },
            {this->layout.get()},
            {{0, sizeof(float), PWEngine::GPU::ShaderType::Fragment}},
            PWEngine::GPU::RenderPipelineInfo::VertexTopology::Triangle_List,
            PWEngine::GPU::RenderPipelineInfo::CullMode::None,
            PWEngine::GPU::ColorBlend{
                {
                    {
                        PWEngine::GPU::BlendOp::add,
                        PWEngine::GPU::BlendObject::src_alpha,
                        PWEngine::GPU::BlendObject::one_minus_src_alpha,
                        PWEngine::GPU::BlendOp::add,
                        PWEngine::GPU::BlendObject::zero,
                        PWEngine::GPU::BlendObject::one,
                        {true, true, true, true}
                    }
                }, {0, 0, 0, 0}
            },
            false
        };
        this->pipeline = std::make_unique<PWEngine::GPU::RenderPipeline>(instance, pipeline_info);
        float crosshair_size = 0.05;
        std::vector<MyVertex> vertex = {
            {{crosshair_size, crosshair_size}, {1, 1}}, {{-crosshair_size, -crosshair_size}, {0, 0}}, {{-crosshair_size, crosshair_size}, {0, 1}},
            {{crosshair_size, crosshair_size}, {1, 1}}, {{-crosshair_size, -crosshair_size}, {0, 0}}, {{crosshair_size, -crosshair_size}, {1, 0}}
        };
        this->vertex_buffer = std::make_unique<PWEngine::GPU::GPULocalBuffer>(instance, PWEngine::GPU::BufferUsage::vertex, sizeof(MyVertex) * vertex.size(), vertex.data());

        this->binding = this->layout->createBinding();

        std::string err_msg = "";
        auto image = PWEngine::Image::loadTGA("./assets/public/crosshair.tga", err_msg);
        PWEngine::sendLog(this->p_instance->log, PWEngine::LogType::Debug, std::format("Open obj file: Path:{}, Result: {}", "./assets/public/crosshair.tga", err_msg));
        this->image = std::make_unique<PWEngine::GPU::GPUImage>(instance, image.get(), true, false);
        this->image_view = std::make_unique<PWEngine::GPU::GPUImageView>(this->image.get());

        this->binding->update(0, {this->image_view.get()});
    }
};