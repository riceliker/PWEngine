#include "PWEngineCore/backend/gpu.hpp"
#include "../instance/_instance.hpp"
#include "../binding/_binding.hpp"
#include "../pipeline/_pipeline.hpp"
#include "_context.hpp"
#include <cstdint>
#include <memory>
#include <vector>

namespace PWEngine::GPU
{
    ComputeContext::ComputeContext(GPUInstance* instance) : PWEngine::GPU::ComputeContext(instance, 1)
    {
    }
    ComputeContext::ComputeContext(GPUInstance* instance, uint32_t flight_fences_counts) : m_context(std::make_unique<Context>()), flight_fences_counts(flight_fences_counts)
    {
        this->p_instance = instance;

        /* create fences */
        std::vector<VkFence> in_flight_fences;
        in_flight_fences.resize(flight_fences_counts);

        VkFenceCreateInfo fence_info{};
        fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        std::vector<VkSemaphore> wait_semaphores;
        wait_semaphores.resize(flight_fences_counts);
        std::vector<VkSemaphore> signal_semaphores;
        signal_semaphores.resize(flight_fences_counts);

        VkSemaphoreCreateInfo semaphore_info{};
        semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        for (size_t i = 0; i < flight_fences_counts; i++) {
            if (vkCreateFence(this->p_instance->self->device, &fence_info, nullptr, &in_flight_fences[i]) != VK_SUCCESS) {
                sendLog(this->p_instance->log, LogType::Error, "failed to create fence!");
            }
            if (vkCreateSemaphore(this->p_instance->self->device, &semaphore_info, nullptr, &wait_semaphores[i]) != VK_SUCCESS) {
                sendLog(this->p_instance->log, LogType::Error, "failed to create wait semaphore!");
            }
            if (vkCreateSemaphore(this->p_instance->self->device, &semaphore_info, nullptr, &signal_semaphores[i]) != VK_SUCCESS) {
                sendLog(this->p_instance->log, LogType::Error, "failed to create signal semaphore!");
            }
        }

        this->m_context->in_flight_fences = std::move(in_flight_fences);
        this->m_context->wait_semaphores = std::move(wait_semaphores);
        this->m_context->signal_semaphores = std::move(signal_semaphores);

        /* create command pool */
        VkCommandPool command_pool;
        std::vector<VkCommandBuffer> command_buffers;
        command_buffers.resize(flight_fences_counts);

        QueueFamilyIndices queue_family_indices = findQueueFamilies(this->p_instance->self->adapter);

        VkCommandPoolCreateInfo pool_info{};
        pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        pool_info.queueFamilyIndex = queue_family_indices.graphics_family.value();

        if (vkCreateCommandPool(this->p_instance->self->device, &pool_info, nullptr, &command_pool) != VK_SUCCESS)
            sendLog(this->p_instance->log, LogType::Error, "failed to create command pool!");

        VkCommandBufferAllocateInfo alloc_info{};
        alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        alloc_info.commandPool = command_pool;
        alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        alloc_info.commandBufferCount = (uint32_t) command_buffers.size();

        if (vkAllocateCommandBuffers(this->p_instance->self->device, &alloc_info, command_buffers.data()) != VK_SUCCESS)
            sendLog(this->p_instance->log, LogType::Error, "failed to allocate command buffers!");

        /* move */
        this->m_context->command_pool = command_pool;
        this->m_context->command_buffers = std::move(command_buffers);
    }

    ComputeContext::~ComputeContext()
    {
        vkDestroyCommandPool(this->p_instance->self->device, this->m_context->command_pool, nullptr);
        for (auto wait_semaphore: this->m_context->wait_semaphores) {
            vkDestroySemaphore(this->p_instance->self->device, wait_semaphore, nullptr);
        }
        for (auto signal_semaphore: this->m_context->signal_semaphores)
        {
            vkDestroySemaphore(this->p_instance->self->device, signal_semaphore, nullptr);
        }
        for (auto in_flight_fence: this->m_context->in_flight_fences) {
            vkDestroyFence(this->p_instance->self->device, in_flight_fence, nullptr);
        }
    }

    void ComputeContext::waitFence()
    {
        vkWaitForFences(this->p_instance->self->device, 1, &this->m_context->in_flight_fences[this->flight_fences_index], VK_TRUE, UINT64_MAX);
    }

    void ComputeContext::resetFence()
    {
        vkResetFences(this->p_instance->self->device, 1, &this->m_context->in_flight_fences[this->flight_fences_index]);
    }

    void ComputeContext::beginCommand()
    {
        vkResetCommandBuffer(this->m_context->command_buffers[this->flight_fences_index], /*VkCommandBufferResetFlagBits*/ 0);
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        if (vkBeginCommandBuffer(this->m_context->command_buffers[this->flight_fences_index], &beginInfo) != VK_SUCCESS)
            sendLog(this->p_instance->log, LogType::Error, "failed to begin recording command buffer!");
    }

    void ComputeContext::endCommand()
    {
        if (vkEndCommandBuffer(this->m_context->command_buffers[this->flight_fences_index]) != VK_SUCCESS)
            sendLog(this->p_instance->log, LogType::Error, "failed to record command buffer!");

        VkSubmitInfo submit_info{};
        submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

        VkSemaphore wait_semaphores[] = {this->m_context->wait_semaphores[this->flight_fences_index]};
        VkPipelineStageFlags wait_stages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
        submit_info.waitSemaphoreCount = 1;
        submit_info.pWaitSemaphores = wait_semaphores;
        submit_info.pWaitDstStageMask = wait_stages;
        submit_info.commandBufferCount = 1;
        submit_info.pCommandBuffers = &this->m_context->command_buffers[this->flight_fences_index];
    
        VkSemaphore signal_semaphores[] = {this->m_context->signal_semaphores[this->flight_fences_index]};
        submit_info.signalSemaphoreCount = 1;
        submit_info.pSignalSemaphores = signal_semaphores;
    
        /* notice: the graphic queue is not thread safety. */
        this->p_instance->threadSafetyVisit([this, submit_info](){
            if (vkQueueSubmit(this->p_instance->self->graphics_queue, 1, &submit_info, this->m_context->in_flight_fences[this->flight_fences_index]) != VK_SUCCESS)
                sendLog(this->p_instance->log, LogType::Error, "failed to submit draw command buffer!");
        }); 
    }

    void ComputeContext::bindPipeline(IPipeline *pipeline)
    {
        switch (pipeline->type) 
        {
        case IPipeline::PipelineType::Render:
            vkCmdBindPipeline(this->m_context->command_buffers[this->flight_fences_index], VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->self->pipeline);
        break;
        case IPipeline::PipelineType::Compute:
            vkCmdBindPipeline(this->m_context->command_buffers[this->flight_fences_index], VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->self->pipeline);
        break;
        }
    }

    void ComputeContext::bindDescriptor(IPipeline* pipeline, std::vector<DescriptorSet*> bindings)
    {
        std::vector<VkDescriptorSet> descriptor_sets_list;
        for (const auto& binding : bindings)
        {
            descriptor_sets_list.push_back(binding->self->layout);
        }
        switch (pipeline->type) 
        {
        case IPipeline::PipelineType::Render:
            vkCmdBindDescriptorSets(this->m_context->command_buffers[this->flight_fences_index], VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->self->pipeline_layout, 0, descriptor_sets_list.size(), descriptor_sets_list.data(), 0, nullptr);
        break;
        case IPipeline::PipelineType::Compute:
            vkCmdBindDescriptorSets(this->m_context->command_buffers[this->flight_fences_index], VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->self->pipeline_layout, 0, descriptor_sets_list.size(), descriptor_sets_list.data(), 0, nullptr);
        break;
        }
        
    }

    void ComputeContext::bindConstant(IPipeline* pipeline, ShaderType type, Size2<uint32_t> range, void* data)
    {
        VkShaderStageFlags stage;
        switch (type) 
        {
        case ShaderType::Vertex:
            stage = VK_SHADER_STAGE_VERTEX_BIT;
        break;
        case ShaderType::Fragment:
            stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        break;
        case ShaderType::Compute:
            stage = VK_SHADER_STAGE_COMPUTE_BIT;
        break;
        case ShaderType::VertexFragment:
            stage = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        break;
        case ShaderType::VertexCompute:
            stage = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT;
        break;
        case ShaderType::FragmentCompute:
            stage = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        break;
        case ShaderType::VertexFragmentCompute:
            stage = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        break;
        }
        vkCmdPushConstants(this->m_context->command_buffers[this->flight_fences_index], pipeline->self->pipeline_layout, stage, range.x, range.y, data);
    }

    void ComputeContext::dispatch(Size3<uint32_t> group_size)
    {
        vkCmdDispatch(this->m_context->command_buffers[this->flight_fences_index], group_size.x, group_size.y, group_size.z);
    }
}