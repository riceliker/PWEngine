#include "PWEngineFile/image.hpp"
#include "PWEngineBackend/gpu.hpp"
#include "PWEngineFrontend/FlexUI.hpp"
#include <memory>
#include <optional>

namespace PWEngine::FlexUI 
{
    static inline uint8_t hexParser(std::string& text, size_t off)
    {
        if (off + 1 >= text.size()) return 0;
        char tmp[3] = { text[off], text[off+1], '\0' };
        return static_cast<uint8_t>(std::strtol(tmp, nullptr, 16));
    }

    static inline Color hex2rgba(std::string text)
    {
        if (!text.empty() && text[0] == '#')
            text = text.substr(1);

        return {
            hexParser(text, 0),
            hexParser(text, 2),
            hexParser(text,4),
            static_cast<uint8_t>(((text.size() >= 8) ? hexParser(text, 6) : 0xFF))
        };
    }

    void CanvasScene::addImage(std::string name, Image::Image* image)
    {
        this->image_map[name] = std::make_unique<GPU::GPUImage>(this->p_process->p_instance, image, true, false);
    }

    std::optional<GPU::GPUImage*> UINode::setImage(CanvasScene* scene, std::string name)
    {
        auto iter = scene->image_map.find(name);
        if (iter != scene->image_map.end()) {
            return iter->second.get();
        } 

        if (name[0] == '#') {
            Color color = hex2rgba(name);
            Image::Image image{};
            image.data = {color.r, color.g, color.b, color.a};
            image.depth = 32;
            image.width = 1;
            image.height = 1;
            
            auto gpu_image = std::make_unique<GPU::GPUImage>(scene->p_process->p_instance, &image, true, false);
            auto _image = gpu_image.get();
            scene->image_map.insert({name, std::move(gpu_image)});
            return _image;
        } 
        return std::nullopt;
    }
}