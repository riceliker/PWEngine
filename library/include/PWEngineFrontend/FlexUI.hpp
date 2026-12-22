#pragma once

#include "PWEngineBackend/app.hpp"
#include "PWEngineBackend/gpu.hpp"



namespace PWEngine::FlexUI 
{
    static constexpr std::string vertex_shader_code = R"(
    
    )";


    // class CanvasScene : GPU::RenderPipeline
    // {
    //     CanvasScene(App::WindowProcess* procsss) 
    //     : GPU::RenderPipeline(procsss->p_instance, {
    //         compil
    //         std::variant<std::vector<char>, std::vector<uint32_t>> fragment_shader_code;
    //         std::vector<VertexBinding> vertex_binding;
    //         std::vector<VertexInput> vertex_formats;
    //         std::vector<DescriptorLayout*> binding_layout;
    //         std::vector<PushConstant> push_constant_layout;
    //         enum class VertexTopology {Triangle_List, Triangle_Strip} topology;
    //         enum class CullMode {Front, Back, None} cull_mode;
    //         std::optional<ColorBlend> color_blend;
    //         std::optional<DepthStencilInfo> depth_stencil;
    //     }) 
    //     {

    //     }
    // }
}