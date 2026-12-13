#include "PWEngineCore/backend/gpu.hpp"
#include "../memory/_memory.hpp"
#include "_context.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace PWEngine::GPU 
{
    RenderContext::RenderContext(GPUInstance* instance) : ComputeContext(instance)
    {
    }
    RenderContext::RenderContext(GPUInstance* instance, size_t flight_fences_counts) : ComputeContext(instance, flight_fences_counts)
    {
    }
    void RenderContext::setViewPort(Vec2<int32_t> offset, Vec2<uint32_t> size, Vec2<float> depth_area)
    {
        VkViewport viewport{};
        viewport.x = offset.x;
        viewport.y = offset.y;
        viewport.width = (float) size.x;
        viewport.height = (float) size.y;
        viewport.minDepth = depth_area.x;
        viewport.maxDepth = depth_area.y;   
        vkCmdSetViewport(this->m_context->command_buffers[this->flight_fences_index], 0, 1, &viewport);
    }

    void RenderContext::setScissor(Vec2<int32_t> offset, Vec2<uint32_t> size)
    {
        VkRect2D scissor{};
        scissor.offset = {offset.x, offset.y};
        scissor.extent = {.width = size.x, .height = size.y};
        vkCmdSetScissor(this->m_context->command_buffers[this->flight_fences_index], 0, 1, &scissor);            
    }

    void RenderContext::beginRendering(RenderResult* result, std::optional<Vec4<float>> background_color, bool is_use_depth)
    {
        // Swapchain Color Image barrier
        VkImageMemoryBarrier color_barrier{};
        color_barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        color_barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        color_barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        color_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        color_barrier.image = result->self->image;
        color_barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        color_barrier.subresourceRange.baseMipLevel = 0;
        color_barrier.subresourceRange.levelCount = 1;
        color_barrier.subresourceRange.baseArrayLayer = 0;
        color_barrier.subresourceRange.layerCount = 1;

        // Depth Image barrier
        VkImageMemoryBarrier depth_barrier{};
        depth_barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        depth_barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        depth_barrier.newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        depth_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        depth_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        depth_barrier.image = result->self->depth_image;
        depth_barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT; /**/
        depth_barrier.subresourceRange.baseMipLevel = 0;
        depth_barrier.subresourceRange.levelCount = 1;
        depth_barrier.subresourceRange.baseArrayLayer = 0;
        depth_barrier.subresourceRange.layerCount = 1;

        VkImageMemoryBarrier barriers[] = {color_barrier, depth_barrier};
        vkCmdPipelineBarrier(
            this->m_context->command_buffers[this->flight_fences_index],
            VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
            0,
            0, nullptr,
            0, nullptr,
            2, barriers
        );
        
        VkRenderingAttachmentInfo color_attachment_info{};
        color_attachment_info.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        color_attachment_info.imageView = result->self->image_view;
        color_attachment_info.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color_attachment_info.loadOp = (background_color.has_value())? VK_ATTACHMENT_LOAD_OP_CLEAR: VK_ATTACHMENT_LOAD_OP_LOAD;
        color_attachment_info.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        auto color = background_color.value_or({0, 0, 0, 0});
        color_attachment_info.clearValue.color = {{color.x ,color.y ,color.z, color.w}};

        VkRenderingAttachmentInfo depth_attachment_info{};
        depth_attachment_info.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        depth_attachment_info.imageView = result->self->depth_image_view;
        depth_attachment_info.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        depth_attachment_info.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depth_attachment_info.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depth_attachment_info.clearValue.depthStencil.depth = 1.0f;
        depth_attachment_info.clearValue.depthStencil.stencil = 0;

        VkRenderingInfo rendering_info{};
        rendering_info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        rendering_info.renderArea.offset = {0, 0};
        rendering_info.renderArea.extent = {.width = result->image_size.x, .height = result->image_size.y};
        rendering_info.layerCount = 1;
        rendering_info.colorAttachmentCount = 1;
        rendering_info.pColorAttachments = &color_attachment_info;
        rendering_info.pDepthAttachment = (is_use_depth)? &depth_attachment_info: nullptr;
        rendering_info.pStencilAttachment = VK_NULL_HANDLE;
        
        vkCmdBeginRendering(this->m_context->command_buffers[this->flight_fences_index], &rendering_info);
    }

    void RenderContext::endRendering(RenderResult* result)
    {
        vkCmdEndRendering(this->m_context->command_buffers[this->flight_fences_index]);
        VkImageMemoryBarrier present_barrier{};
        present_barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        present_barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        present_barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        present_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        present_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        present_barrier.image = result->self->image;
        present_barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        present_barrier.subresourceRange.baseMipLevel = 0;
        present_barrier.subresourceRange.levelCount = 1;
        present_barrier.subresourceRange.baseArrayLayer = 0;
        present_barrier.subresourceRange.layerCount = 1;

        vkCmdPipelineBarrier(
            this->m_context->command_buffers[this->flight_fences_index],
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
            0,
            0, nullptr,
            0, nullptr,
            1, &present_barrier
        );
    }

    void RenderContext::bindVertices(std::vector<IGPUBuffer*> buffers, std::vector<uint64_t> offset)
    {
        std::vector<VkBuffer> vertex_buffers; 
        for (const auto& buffer : buffers)
        {
            vertex_buffers.push_back(buffer->self->buffer);
        }
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(this->m_context->command_buffers[this->flight_fences_index], 0, vertex_buffers.size(), vertex_buffers.data(), offsets);
    }

    void RenderContext::bindIndexs(IGPUBuffer* buffer, InputUintType size)
    {
        VkBuffer index_buffer = buffer->self->buffer;
        VkIndexType type;
        switch (size) 
        {
        case InputUintType::u8:
            type = VK_INDEX_TYPE_UINT8_KHR;
        break;
        case InputUintType::u16:
            type = VK_INDEX_TYPE_UINT16;
        break;
        case InputUintType::u32:
            type = VK_INDEX_TYPE_UINT32;
        break;
        }
        vkCmdBindIndexBuffer(this->m_context->command_buffers[this->flight_fences_index], index_buffer, 0, VK_INDEX_TYPE_UINT32);
    }

    void RenderContext::draw(Vec2<uint64_t> vertex_range, Vec2<uint64_t> instance_range)
    {
        vkCmdDraw(this->m_context->command_buffers[this->flight_fences_index], vertex_range.y, instance_range.y, vertex_range.x, instance_range.x);
    }
}