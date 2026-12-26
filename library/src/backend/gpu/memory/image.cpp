#include "_memory.hpp"
#include <memory>
namespace PWEngine::GPU 
{
    GPUImage::GPUImage(GPUInstance* instance, Image::Image* cpu_image, bool is_SRGB, bool is_use_mipmap) : self(std::make_unique<Impl>())
    {
        this->p_instance = instance;

        //// Image ////
        size_t size = cpu_image->width * cpu_image->height * cpu_image->depth / 8;
        if (is_use_mipmap)
        {
            uint32_t mip_level = std::max(log(std::max(cpu_image->width, cpu_image->height)), 1.0);
            this->self->mip_level = mip_level;
            
        } 
        else 
        {
            this->self->mip_level = 1;
        }

        /* staging buffer */
        VkBuffer staging_buffer;
        VkDeviceMemory staging_memory;
 
        VkBufferCreateInfo staging_buffer_info{};
        staging_buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        staging_buffer_info.size = size;
        staging_buffer_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        staging_buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        if (vkCreateBuffer(p_instance->self->device, &staging_buffer_info, nullptr, &staging_buffer) != VK_SUCCESS) 
            sendLog(p_instance->log, LogType::Error, "failed to allocate buffer memory!");
        
        VkMemoryAllocateInfo staging_alloc_info = getBufferAllocatorInfo(p_instance, staging_buffer, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        if (vkAllocateMemory(p_instance->self->device, &staging_alloc_info, nullptr, &staging_memory) != VK_SUCCESS) 
            sendLog(p_instance->log, LogType::Error, "failed to allocate buffer memory!");
        vkBindBufferMemory(p_instance->self->device, staging_buffer, staging_memory, 0);

        /* copy data */
        void* temp;
        vkMapMemory(p_instance->self->device, staging_memory, 0, size, 0, &temp);
        memcpy(temp, cpu_image->data.data(), size);
        vkUnmapMemory(p_instance->self->device, staging_memory);


        VkImage image;
        VkDeviceMemory memory;

        VkImageCreateInfo image_create_info{};
        image_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        image_create_info.imageType = VK_IMAGE_TYPE_2D;
        image_create_info.extent.width = cpu_image->width;
        image_create_info.extent.height = cpu_image->height;
        image_create_info.extent.depth = 1;
        image_create_info.mipLevels = this->self->mip_level;
        image_create_info.arrayLayers = 1;
        if (is_SRGB) {
            image_create_info.format = VK_FORMAT_R8G8B8A8_SRGB;
        } else {
            image_create_info.format = VK_FORMAT_R8G8B8A8_UNORM;
        }

        image_create_info.tiling = VK_IMAGE_TILING_OPTIMAL;
        image_create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        image_create_info.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        image_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        image_create_info.samples = VK_SAMPLE_COUNT_1_BIT;
        image_create_info.flags = 0; // Optional

        if (vkCreateImage(instance->self->device, &image_create_info, nullptr, &image) != VK_SUCCESS) 
            sendLog(instance->log, LogType::Error, "failed to create image!");
        
        VkMemoryRequirements mem_requirements;
        vkGetImageMemoryRequirements(instance->self->device, image, &mem_requirements);

        VkMemoryAllocateInfo alloc_info = getImageAllocatorInfo(instance, image, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        
        if (vkAllocateMemory(instance->self->device, &alloc_info, nullptr, &memory) != VK_SUCCESS) 
            sendLog(instance->log, LogType::Error, "failed to allocate buffer memory!");

        vkBindImageMemory(instance->self->device, image, memory, 0);

        /* make image */
        transitionImageLayoutCommand(this->p_instance, this->self->mip_level, image, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        copyBufferToImageCommand(this->p_instance, staging_buffer, image, {cpu_image->width, cpu_image->height});

        generateMipmapCommand(this->p_instance, this->self->mip_level, {cpu_image->width, cpu_image->height}, image);
        
        vkDestroyBuffer(this->p_instance->self->device, staging_buffer, nullptr);
        vkFreeMemory(this->p_instance->self->device, staging_memory, nullptr);

        this->self->image = image;
        this->self->memory = memory;
        //// View ////
        VkImageView texture_image_view;
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = image;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.baseMipLevel = 0;
        viewInfo.subresourceRange.levelCount = this->self->mip_level;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount = 1;
        if (vkCreateImageView(this->p_instance->self->device, &viewInfo, nullptr, &texture_image_view) != VK_SUCCESS)
            sendLog(this->p_instance->log, LogType::Error, "failed to create texture image view!");

        VkSampler texture_sampler;
        VkSamplerCreateInfo samplerInfo{};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.anisotropyEnable = VK_TRUE;

        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(this->p_instance->self->adapter, &properties);
        samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
        samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        samplerInfo.unnormalizedCoordinates = VK_FALSE;
        samplerInfo.compareEnable = VK_FALSE;
        samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        samplerInfo.mipLodBias = 0.0f;
        samplerInfo.minLod = 0.0f;
        samplerInfo.maxLod = VK_LOD_CLAMP_NONE;
        if (vkCreateSampler(this->p_instance->self->device, &samplerInfo, nullptr, &texture_sampler) != VK_SUCCESS)
            sendLog(this->p_instance->log, LogType::Error, "failed to create texture sampler!");

        this->self->sampler = texture_sampler;
        this->self->view = texture_image_view;
    }

    GPUImage::~GPUImage()
    {
        vkDestroySampler(this->p_instance->self->device, this->self->sampler, nullptr);
        vkDestroyImageView(this->p_instance->self->device, this->self->view, nullptr);

        vkDestroyImage(this->p_instance->self->device, this->self->image, nullptr);
        vkFreeMemory(this->p_instance->self->device, this->self->memory, nullptr);
    }
}