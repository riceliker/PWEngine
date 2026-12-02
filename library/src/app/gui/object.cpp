#include "pwengine/app.hpp"
#include "pwengine/math.hpp"
#include <memory>
#include <tuple>

namespace PWEngine::App 
{
    GUIObject::GUIObject(GUILayer* p_layer) 
    {
        this->binding = p_layer->layout->createBinding();
        this->buffer = std::make_unique<PWEngine::GPU::GPUBindingBuffer>(p_layer->p_instance, PWEngine::GPU::BufferUsage::vertex, sizeof(GUIVertex) * 6);
    }

    void GUIObject::setTransform(Vec2<float> position, Vec2<float> size)
    {
        this->position = position; 
        this->size = size;
        std::vector<GUIVertex> vertex = {
            {this->position, {0, 0}}, {this->position + this->size, {1, 1}}, {this->position + Vec2<float>{0, this->size.y}, {0, 1}},
            {this->position, {0, 0}}, {this->position + this->size, {1, 1}}, {this->position + Vec2<float>{this->size.x, 0}, {1, 0}}
        };    
        memcpy(this->buffer->map_pointer, vertex.data() ,sizeof(GUIVertex) * 6); 
    }

    std::tuple<Vec2<float>, Vec2<float>> GUIObject::getTransform()
    {
        return std::make_tuple(this->position, this->size);
    }

    void GUIObject::setTexture(GUITexture* texture)
    {
        this->texture = texture;
        this->binding->update(0, {this->texture->view.get()});
    }
}