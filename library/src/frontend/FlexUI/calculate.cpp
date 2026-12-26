#include "PWEngine/math.hpp"
#include "PWEngineBackend/gpu.hpp"
#include "PWEngineFile/json.hpp"
#include "PWEngineFrontend/FlexUI.hpp"
#include <algorithm>

namespace PWEngine::FlexUI 
{
    struct NodeStackInputContext
    {
        UINode* node;
        bool is_visible;
        Vec2 box;
        uint32_t depth;
    };

    Vec2 ready_r(CanvasScene* scene, NodeStackInputContext input)
    {
        bool visible = false;
        
        if (input.is_visible) /* the input is parent container. */
            visible = input.node->visible;

        Vec2 box_size;
        if (!input.node->nodes.empty()) {
            float max_size = 0;
            float sum_size = 0;
            for (auto& next_node : input.node->nodes) {
                NodeStackInputContext next_input{};
                next_input.node = &next_node;
                next_input.is_visible = visible;
                next_input.depth = input.depth + 1;

                if (input.node->is_row) {
                    next_input.box = input.box + Vec2{sum_size, 0};
                    Vec2 next_box = ready_r(scene, next_input);
                    sum_size += next_box.x;
                    max_size = std::max(max_size, next_box.y);
                } else {
                    next_input.box = input.box + Vec2{0, sum_size};
                    Vec2 next_box = ready_r(scene, next_input);
                    sum_size += next_box.y;
                    max_size = std::max(max_size, next_box.x);
                }
            } 
            Vec2 box_size = (input.node->is_row) ? Vec2{sum_size, max_size} : Vec2{max_size, sum_size}; 
            return box_size;
        } else {

            input.node->size.x /= scene->scale_base.x * 2; 
            input.node->size.y /= scene->scale_base.y * 2; 

            if (input.is_visible) {
                Rect rect(scene->layout.get());
                rect.setVertex(input.box, input.box + input.node->size, {0, 0}, {1, 1});
                auto maybe_image = input.node->setImage(scene, input.node->image);
                if (maybe_image.has_value()) {
                    rect.bindImage(maybe_image.value());
                    scene->rect_queue.push_back(std::move(rect));
                } else {
                    sendLog(scene->p_process->p_instance->log, LogType::Warn, "[FlexUI] The Image name: " + input.node->image + " is not found.");
                }
            }
            return input.node->size;
        }
    }

    std::string CanvasScene::ready()
    { 
        NodeStackInputContext input{};
        input.node = &this->root;
        input.is_visible = true;
        input.box = {-1, -1};
        input.depth = 0;

        ready_r(this, input);
        return "";
    }
}