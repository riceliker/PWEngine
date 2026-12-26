#pragma once

#include "PWEngine/math.hpp"
#include "PWEngineBackend/app.hpp"
#include "PWEngineBackend/gpu.hpp"

#include "PWEngineFile/image.hpp"
#include "PWEngineFile/json.hpp"

#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace PWEngine::FlexUI 
{
    struct FlexUIVertex 
    {
        Vec2 position;
        Vec2 uv;
        bool operator==(const FlexUIVertex&) const = default;
    }; 

    class CanvasScene; 
    class UIContainer;
    class UIMargin;
    class UIBox;

    struct Rect
    {
    private:
        std::vector<FlexUIVertex> curr_vertex;
    public:
        std::unique_ptr<GPU::GPUBindingBuffer> vertex_buffer;
        std::unique_ptr<GPU::DescriptorSet> set;
        Rect(GPU::DescriptorLayout* layout)
        {
            this->vertex_buffer = std::make_unique<GPU::GPUBindingBuffer>(layout->p_instance, GPU::BufferUsage::vertex, 6 * sizeof(FlexUIVertex));
            this->set = layout->createBinding();
        }

        void setVertex(Vec2 begin_pos, Vec2 end_pos, Vec2 begin_uv, Vec2 end_uv)
        {
            std::vector<FlexUIVertex> vertex = {
                {begin_pos, begin_uv}, {end_pos, end_uv}, {{end_pos.x, begin_pos.y}, {end_uv.x, begin_uv.y}},
                {begin_pos, begin_uv}, {end_pos, end_uv}, {{begin_pos.x, end_pos.y}, {begin_uv.x, end_uv.y}}
            };
            if (vertex != curr_vertex) {
                memcpy(vertex_buffer->map_pointer, vertex.data(), 6 * sizeof(FlexUIVertex));
                curr_vertex = vertex;
            }
        }

        void bindImage(GPU::GPUImage* image)
        {
            this->set->update(0, {image});
        }
    };

    struct UINode
    {
        std::string image;
        bool is_row = false;
        bool visible = true;
        Vec2 size;
        uint8_t z_index;
        std::optional<GPU::GPUImage*> setImage(CanvasScene* scene, std::string name);
        std::vector<UINode> nodes;
    };

    struct CanvasScene
    {
        std::unique_ptr<GPU::RenderPipeline> pipeline;
        std::unique_ptr<PWEngine::GPU::DescriptorLayout> layout;

        const Vec2 scale_base;
        std::unordered_map<std::string, std::unique_ptr<GPU::GPUImage>> image_map;
        UINode root;

        std::vector<Rect> rect_queue;

        App::WindowProcess* p_process;

        CanvasScene(App::WindowProcess* procsss, Vec2 scale_base);  
        void addImage(std::string name, Image::Image* image);
        std::string ready();
        void render(GPU::RenderResult* result, std::optional<Color> background); 
    };
}