#include "pwengine/app.hpp"
#include "pwengine/gpu.hpp"
#include "pwengine/math.hpp"
#include <cstdint>
#include <map>
#include <memory>
#include <optional>

namespace PWEngine::App 
{
    static const std::string gui_layer_vertex_shader_code = R"(
        #version 450

        layout(location = 0) in vec2 in_position;
        layout(location = 1) in vec2 in_uv;

        layout(location = 0) out vec2 frag_uv;

        void main() {
            gl_Position = vec4(in_position, 0.0, 1.0);
            frag_uv = in_uv;
        } 
    )";

    static const std::string gui_layer_fragment_shader_code = R"(
        #version 450

        layout(location = 0) in vec2 frag_uv;
        layout(location = 0) out vec4 out_color;

        layout(set = 0, binding = 0) uniform sampler2D texture_sampler;

        void main() {
            out_color = texture(texture_sampler, frag_uv);
        }
    )";

    GUILayer::GUILayer(GPU::GPUInstance* instance)
    {
        this->p_instance = instance;

        this->texture_dict = std::make_unique<DupDictionary<GUITexture>>();
        this->gui_dict = std::make_unique<DupDictionary<GUIObject>>();

        std::vector<PWEngine::GPU::BindingInfo> uniform_binding_info = {
            {0, 1, PWEngine::GPU::ShaderType::Fragment, PWEngine::GPU::BindingType::image_sampler},
        };
        this->layout = std::make_unique<PWEngine::GPU::BindingLayout>(instance, uniform_binding_info);

        PWEngine::GPU::RenderPipelineInfo pipeline_info = {
            PWEngine::GPU::compilerShader(gui_layer_vertex_shader_code, PWEngine::GPU::ShaderType::Vertex, "main").value(),
            PWEngine::GPU::compilerShader(gui_layer_fragment_shader_code, PWEngine::GPU::ShaderType::Fragment, "main").value(),
            {{0,sizeof(GUIVertex)}},
            {
                {0, 0, offsetof(GUIVertex, position), PWEngine::GPU::VertexInput::Type::f32, PWEngine::GPU::VertexInput::Length::vec2},
                {0, 1, offsetof(GUIVertex, uv), PWEngine::GPU::VertexInput::Type::f32, PWEngine::GPU::VertexInput::Length::vec2},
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
            std::nullopt,
        };
        this->pipeline = std::make_unique<PWEngine::GPU::RenderPipeline>(instance, pipeline_info); 
    }

    void GUILayer::drawAll(GPU::WindowRecordCommand* cmd, GPU::ResultImage* result)
    {
        std::multimap<uint16_t, GUIObject*> render_index;
        for (const auto& obj : this->gui_dict->objects) {
            if (obj.second->is_visible)
                render_index.insert({obj.first->z_index, obj.first});
        }
        cmd->bindPipeline(this->pipeline.get());
        for (const auto& obj : render_index) {
            cmd->Rendering(result, std::nullopt, false, [&](PWEngine::GPU::RenderingCommand* rendering){
                cmd->bindBinding(this->pipeline.get(), {obj.second->binding.get()});
                rendering->bindVertices({obj.second->buffer.get()}, {0});
                rendering->draw(6, 1, 0, 0);
            });
        }
    }

    std::unique_ptr<std::vector<GUIObject*>> GUILayer::findObjectByZIndex(uint16_t start, uint16_t end)
    {
        auto object_list = std::make_unique<std::vector<GUIObject*>>();
        for (const auto& obj : this->gui_dict->objects) {
            if (start < obj.first->z_index && obj.first->z_index < end) {
                object_list->push_back(obj.first);
            }
        }
        return object_list;
    }
    std::unique_ptr<std::vector<GUIObject*>> GUILayer::findObjectInArea(Vec2<uint32_t> start, Vec2<uint32_t> end)
    {
        auto object_list = std::make_unique<std::vector<GUIObject*>>();
        for (const auto& obj : this->gui_dict->objects) {
            if (start.x < obj.first->position.x && start.y < obj.first->position.y &&
                end.x > obj.first->position.x + obj.first->size.x && end.y > obj.first->position.y + obj.first->size.y)
                    object_list->push_back(obj.first);
        }
        return object_list;
    }
    std::unique_ptr<std::vector<GUIObject*>> GUILayer::findObjectInPosition(Vec2<uint32_t> position)
    {
        auto object_list = std::make_unique<std::vector<GUIObject*>>();
        for (const auto& obj : this->gui_dict->objects) {
            if (position.x < obj.first->position.x && position.y < obj.first->position.y &&
                position.x > obj.first->position.x + obj.first->size.x && position.y > obj.first->position.y + obj.first->size.y)
                    object_list->push_back(obj.first);
        }
        return object_list;
    }
        
}