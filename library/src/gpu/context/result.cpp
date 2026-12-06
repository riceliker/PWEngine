#include "PWEngine/backend/gpu.hpp"
#include "gpu/memory/_memory.hpp"
#include "_context.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

namespace PWEngine::GPU 
{
    RenderResultBuilder::RenderResultBuilder(GPUImage* image, Vec2<uint32_t> image_size, bool is_depth)
    {
        this->p_image = image;

        this->temp = std::make_unique<RenderResult>();
        this->temp->image_size = image_size;
        this->temp->self->image = image->self->image;

        VkImageViewCreateInfo create_info{};
        create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        create_info.image = this->temp->self->image;
        create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        create_info.format = VK_FORMAT_B8G8R8A8_SRGB;
        create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        create_info.subresourceRange.baseMipLevel = 0;
        create_info.subresourceRange.levelCount = 1;
        create_info.subresourceRange.baseArrayLayer = 0;
        create_info.subresourceRange.layerCount = 1;

        if (vkCreateImageView(this->p_image->p_instance->self->device, &create_info, nullptr, &this->temp->self->image_view) != VK_SUCCESS) 
            sendLog(this->p_image->p_instance->log, LogType::Error,  "failed to create image views!");  

        if (is_depth) {
            CreateImageInfo depth_info = {
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                {image_size.x, image_size.y},
                1,
                ImageFormat::D_F32_S_U8
            };
            auto [depth_image, depth_image_memory] = createDepthImage(image->p_instance, depth_info).value();

            VkImageView depth_image_view;
            VkImageViewCreateInfo viewInfo{};
            viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            viewInfo.image = depth_image;
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
            viewInfo.format = VK_FORMAT_D32_SFLOAT_S8_UINT;
            viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
            viewInfo.subresourceRange.baseMipLevel = 0;
            viewInfo.subresourceRange.levelCount = 1;
            viewInfo.subresourceRange.baseArrayLayer = 0;
            viewInfo.subresourceRange.layerCount = 1;

            
            if (vkCreateImageView(image->p_instance->self->device, &viewInfo, nullptr, &depth_image_view) != VK_SUCCESS)
                sendLog(image->p_instance->log, LogType::Error,  "failed to create depth image view!");
            this->temp->self->depth_image = depth_image;
            this->temp->self->depth_image_view = depth_image_view;
        }
    }

    const RenderResult* RenderResultBuilder::get()
    {
        return this->temp.get();
    }

    RenderResultBuilder::~RenderResultBuilder()
    {
        vkDestroyImage(this->p_image->p_instance->self->device, this->temp->self->depth_image, nullptr);
        vkFreeMemory(this->p_image->p_instance->self->device, this->temp->self->depth_memory, nullptr);
        vkDestroyImageView(this->p_image->p_instance->self->device, this->temp->self->depth_image_view, nullptr);
    }

    RenderResult::RenderResult() : self(std::make_unique<Impl>())
    {
        
    }

    RenderResult::~RenderResult()
    {

    }
}
