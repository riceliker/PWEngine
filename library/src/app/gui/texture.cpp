#include "pwengine/app.hpp"
#include "pwengine/format.hpp"
#include "pwengine/math.hpp"
#include <memory>

namespace PWEngine::App 
{
    GUITexture::GUITexture(GUILayer* layer)
    {
        this->p_layer = layer;
    }
    void GUITexture::setImage(Format::Image* image)
    {
        this->image = std::make_unique<PWEngine::GPU::GPUImage>(this->p_layer->p_instance, image, true, false);
        this->view = std::make_unique<PWEngine::GPU::GPUImageView>(this->image.get());
    }
    
    void GUITexture::setColor(Vec4<uint8_t> color)
    {
        auto image = std::make_unique<Format::Image>();
        image->depth = 32;
        image->size = {1, 1};
        image->data = {color.x, color.y, color.z, color.w};

        this->image = std::make_unique<PWEngine::GPU::GPUImage>(this->p_layer->p_instance, image.get(), true, true);
        this->view = std::make_unique<PWEngine::GPU::GPUImageView>(this->image.get());
    }
}