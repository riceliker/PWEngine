#include "PWEngineBackend/gpu.hpp"
#include "_context.hpp"
#include "../instance/_instance.hpp"
#include <cstdint>
#include <memory>

namespace PWEngine::GPU
{
    IContext::IContext(GPUInstance* instance) : m_context(std::make_unique<Context>())
    {
        this->p_instance = instance;
        /* create fences */
        std::vector<VkFence> in_flight_fences;
        in_flight_fences.resize(getMaxFlightFences());

        VkFenceCreateInfo fence_info{};
        fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        std::vector<VkSemaphore> wait_semaphores;
        wait_semaphores.resize(getMaxFlightFences());
        std::vector<VkSemaphore> signal_semaphores;
        signal_semaphores.resize(getMaxFlightFences());

        VkSemaphoreCreateInfo semaphore_info{};
        semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        for (size_t i = 0; i < getMaxFlightFences(); i++) {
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
        command_buffers.resize(getMaxFlightFences());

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

    uint32_t IContext::getMaxFlightFences()
    {
        return 1;
    }

    IContext::~IContext()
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

    void IContext::waitFence()
    {
        vkWaitForFences(this->p_instance->self->device, 1, &this->m_context->in_flight_fences[this->flight_fences_index], VK_TRUE, UINT64_MAX);
    }

    void IContext::resetFence()
    {
        vkResetFences(this->p_instance->self->device, 1, &this->m_context->in_flight_fences[this->flight_fences_index]);
    }

    void IContext::beginCommand()
    {
        vkResetCommandBuffer(this->m_context->command_buffers[this->flight_fences_index], /*VkCommandBufferResetFlagBits*/ 0);
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        if (vkBeginCommandBuffer(this->m_context->command_buffers[this->flight_fences_index], &beginInfo) != VK_SUCCESS)
            sendLog(this->p_instance->log, LogType::Error, "failed to begin recording command buffer!");
    }

    void IContext::endCommand()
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
}