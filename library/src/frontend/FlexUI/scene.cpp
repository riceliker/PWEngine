#include "PWEngineBackend/gpu.hpp"
#include "PWEngineFrontend/FlexUI.hpp"
#include "PWEngineBackend/shader.hpp"
#include <memory>

namespace PWEngine::FlexUI 
{
    static const std::string vertex_shader_code = R"(
        #version 450
        layout(location=0) in vec2 in_position;
        layout(location=1) in vec2 in_uv;
        layout(location=0) out vec2 frag_uv;
        void main() {
            gl_Position = vec4(in_position, 0.0, 1.0);
            frag_uv = in_uv;
        }
    )";
    
    static const std::string fragment_shader_code = R"(
        #version 450
        layout(location=0) in vec2 frag_uv;
        layout(location=0) out vec4 out_color;
        layout(set = 0, binding = 0) uniform sampler2D texture_sampler;
        void main() {
            out_color = texture(texture_sampler, frag_uv);
        }
    )";

    CanvasScene::CanvasScene(App::WindowProcess* procsss, Vec2 scale_base) : scale_base(scale_base)
    {
        this->p_process = procsss;
        std::vector<PWEngine::GPU::DescriptorInfo> layout_info = {
            {0, 1, PWEngine::GPU::ShaderType::Fragment, PWEngine::GPU::BindingType::image_sampler},
        };
        this->layout = std::make_unique<GPU::DescriptorLayout>(procsss->p_instance, layout_info);

        GPU::RenderPipelineInfo pipeline_info = {
            Shader::compilerShader(vertex_shader_code, Shader::ShaderType::Vertex, "main").value(),
            Shader::compilerShader(fragment_shader_code, Shader::ShaderType::Fragment, "main").value(),
            {{0,sizeof(FlexUIVertex)}},
            {
                {0, 0, offsetof(FlexUIVertex, position), PWEngine::GPU::VertexInput::Type::f32, PWEngine::GPU::VertexInput::Length::vec2},
                {0, 1, offsetof(FlexUIVertex, uv), PWEngine::GPU::VertexInput::Type::f32, PWEngine::GPU::VertexInput::Length::vec2},
            },
            { this->layout.get() },
            {},
            GPU::RenderPipelineInfo::VertexTopology::Triangle_List, 
            GPU::RenderPipelineInfo::CullMode::None,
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
        this->pipeline = std::make_unique<GPU::RenderPipeline>(procsss->p_instance, pipeline_info);
        this->rect_queue = std::vector<Rect>();
    } 

    void CanvasScene::render(GPU::RenderResult* result, std::optional<Color> background)
    {
        this->p_process->bindPipeline(this->pipeline.get());
        this->p_process->beginRendering(result, background, false);
        for (const auto& rect : this->rect_queue) {
            this->p_process->bindDescriptor(this->pipeline.get(), {rect.set.get()});
            this->p_process->bindVertices({rect.vertex_buffer.get()}, {0});
            this->p_process->draw({0, 6}, {0, 1});
        }   
        this->p_process->endRendering(result);  
    }
}