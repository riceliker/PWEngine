#include "PWEngine/backend/window.hpp"
#include "PWEngine/backend/gpu.hpp"
#include "PWEngine/log.hpp"
#include "PWEngine/backend/window.hpp"
#include "gpu/memory/_memory.hpp"
#include "window/_window.hpp"
#include "gpu/instance/_instance.hpp"
#include "_context.hpp"
#include <cstdint>
#include <format>
#include <memory>
#include <vector>


namespace PWEngine::GPU
{
    struct SwapchainSupportDetails
    {
        VkSurfaceCapabilitiesKHR capabilities;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;
    };

    static inline SwapchainSupportDetails querySwapchainSupport(VkPhysicalDevice device, VkSurfaceKHR surface)
    {
        SwapchainSupportDetails details;

        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
            device, surface, &details.capabilities);

        uint32_t formatCount;
        vkGetPhysicalDeviceSurfaceFormatsKHR(
            device, surface, &formatCount, nullptr);

        if (formatCount != 0)
        {
            details.formats.resize(formatCount);
            vkGetPhysicalDeviceSurfaceFormatsKHR(
                device, surface, &formatCount, details.formats.data());
        }

        uint32_t present_mode_count;
        vkGetPhysicalDeviceSurfacePresentModesKHR(
            device, surface, &present_mode_count, nullptr);

        if (present_mode_count != 0)
        {
            details.presentModes.resize(present_mode_count);
            vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &present_mode_count, details.presentModes.data());
        }

        return details;
    }

    static inline VkExtent2D chooseSwapExtent(GLFWwindow* window, const VkSurfaceCapabilitiesKHR& capabilities) {
        if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
            return capabilities.currentExtent;
        } else {
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);

            VkExtent2D actualExtent = {
                static_cast<uint32_t>(width),
                static_cast<uint32_t>(height)
            };

            actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
            actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);

            return actualExtent;
        }
    }

    WindowContext::WindowContext(PWEngine::Window::WindowManager* manager, GPUInstance* instance, uint32_t flight_fence_counts) : RenderContext(instance, flight_fence_counts), WindowProcess(manager), m_swapchain(std::make_unique<Swapchain>())
    {
        VkSurfaceKHR surface;
        auto res = glfwCreateWindowSurface(instance->self->instance, this->m_window->window, nullptr, &surface);
        if (res != VK_SUCCESS) {
            sendLog(this->p_instance->log, LogType::Error, std::format("failed to create window surface! code{}", (int)res));
        }
        this->m_swapchain->surface = surface;
   
        this->createSwapchain();
    }

    WindowContext::~WindowContext()
    {   
        for (auto image_view : this->m_swapchain->image_views) {
            vkDestroyImageView(this->p_instance->self->device, image_view, nullptr);
        }
        for (auto image : this->m_swapchain->images) {
            vkDestroyImage(this->p_instance->self->device, image, nullptr);
        }
        vkDestroyImageView(this->p_instance->self->device, this->m_swapchain->depth_image_view, nullptr);
        vkDestroyImage(this->p_instance->self->device, this->m_swapchain->depth_image, nullptr);
        vkFreeMemory(this->p_instance->self->device, this->m_swapchain->depth_memory, nullptr);

        vkDestroySwapchainKHR(this->p_instance->self->device, this->m_swapchain->swapchain, nullptr);
        vkDestroySurfaceKHR(this->p_instance->self->instance, this->m_swapchain->surface, nullptr);
    }

    void WindowContext::createSwapchain()
    {
        /* create swapchain */
        VkSwapchainKHR swapchain;
        std::vector<VkImage> swapchain_images;
        std::vector<VkImageView> swapchain_image_views;
        
        SwapchainSupportDetails swapchain_support = querySwapchainSupport(p_instance->self->adapter, this->m_swapchain->surface);

        VkSurfaceFormatKHR available_format;
        available_format.format = VK_FORMAT_B8G8R8A8_SRGB;
        available_format.colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;

        VkSurfaceFormatKHR surface_format = available_format;
        //VkPresentModeKHR present_mode = chooseSwapPresentMode(swapchain_support.presentModes);
        VkPresentModeKHR present_mode = VK_PRESENT_MODE_FIFO_KHR;

        VkExtent2D extent = chooseSwapExtent(this->m_window->window, swapchain_support.capabilities);

        uint32_t image_count = swapchain_support.capabilities.minImageCount + 1;
        if (swapchain_support.capabilities.maxImageCount > 0 && image_count > swapchain_support.capabilities.maxImageCount)
            image_count = swapchain_support.capabilities.maxImageCount;

        VkSwapchainCreateInfoKHR create_info{};
        create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        create_info.surface = this->m_swapchain->surface;

        create_info.minImageCount = image_count;
        create_info.imageFormat = surface_format.format;
        create_info.imageColorSpace = surface_format.colorSpace;
        create_info.imageExtent = extent;
        create_info.imageArrayLayers = 1;
        create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

        QueueFamilyIndices indices = findQueueFamilies(this->p_instance->self->adapter);
        uint32_t queue_family_indices[] = {indices.graphics_family.value()};

        create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;

        create_info.preTransform =
            swapchain_support.capabilities.currentTransform;
        create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        create_info.presentMode = present_mode;
        create_info.clipped = VK_TRUE;

        create_info.oldSwapchain = VK_NULL_HANDLE;

        if (vkCreateSwapchainKHR(this->p_instance->self->device, &create_info, nullptr, &swapchain) != VK_SUCCESS)
            sendLog(this->p_instance->log, LogType::Error, "failed to create swap chain!");

        this->m_swapchain->swapchain = swapchain;

        /* create Image */
        vkGetSwapchainImagesKHR(this->p_instance->self->device, swapchain, &image_count, nullptr);
        swapchain_images.resize(image_count);
        vkGetSwapchainImagesKHR(this->p_instance->self->device, swapchain, &image_count, swapchain_images.data());

        swapchain_image_views.resize(image_count);

        for (size_t i = 0; i < image_count; i++) 
        {
            VkImageViewCreateInfo create_info{};
            create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            create_info.image = swapchain_images[i];
            create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
            create_info.format = available_format.format;
            create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
            create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
            create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
            create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
            create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            create_info.subresourceRange.baseMipLevel = 0;
            create_info.subresourceRange.levelCount = 1;
            create_info.subresourceRange.baseArrayLayer = 0;
            create_info.subresourceRange.layerCount = 1;

            if (vkCreateImageView(this->p_instance->self->device, &create_info, nullptr, &swapchain_image_views[i]) != VK_SUCCESS) 
                sendLog(this->p_instance->log, LogType::Error, "failed to create image views!");  
        }
        this->m_swapchain->images = std::move(swapchain_images);
        this->m_swapchain->image_views = std::move(swapchain_image_views);
        
        /* create depth */
        CreateImageInfo depth_info = {
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            {extent.width, extent.height},
            1,
            ImageFormat::D_F32_S_U8
        };
        auto [depth_image, depth_image_memory] = createDepthImage(this->p_instance, depth_info).value();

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
        if (vkCreateImageView(this->p_instance->self->device, &viewInfo, nullptr, &depth_image_view) != VK_SUCCESS)
            sendLog(this->p_instance->log, LogType::Error, "failed to create depth image view!");

        this->m_swapchain->depth_image = depth_image;
        this->m_swapchain->depth_memory = depth_image_memory;
        this->m_swapchain->depth_image_view = depth_image_view;

        this->window_size = {extent.width , extent.height};
    }

    void WindowContext::recreateSwapchain()
    {
        int width = 0, height = 0;
        glfwGetFramebufferSize(this->m_window->window, &width, &height);
        while (width == 0 || height == 0)  {
            glfwGetFramebufferSize(this->m_window->window, &width, &height);
            glfwWaitEvents();
        }
        vkDeviceWaitIdle(this->p_instance->self->device);

        for (auto imageView : this->m_swapchain->image_views) {
            vkDestroyImageView(this->p_instance->self->device, imageView, nullptr);
        }

        vkDestroySwapchainKHR(this->p_instance->self->device, this->m_swapchain->swapchain, nullptr);

        this->createSwapchain();
    }

    void WindowContext::endCommand()
    {
        if (vkEndCommandBuffer(this->m_context->command_buffers[this->flight_fences_index]) != VK_SUCCESS)
            sendLog(this->p_instance->log, LogType::Error, "failed to record command buffer!");

    }

    bool WindowContext::process(double delta)
    {
        /* wait GPU finish */
        this->waitFence();
        /* get next swapchain image index and ouput result */
        VkResult swapchain_result = vkAcquireNextImageKHR(this->p_instance->self->device, this->m_swapchain->swapchain, UINT64_MAX, this->m_context->wait_semaphores[this->flight_fences_index], VK_NULL_HANDLE, &this->swapchain_image_index);
        if (swapchain_result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            this->recreateSwapchain();
            return true;
        }   
        else if (swapchain_result != VK_SUCCESS && swapchain_result != VK_SUBOPTIMAL_KHR) 
        {
            sendLog(this->p_instance->log, LogType::Error, "failed to acquire swap chain image!");
            return true;
        } 
        this->resetFence();
        /* resset fence */
        vkResetCommandBuffer(this->m_context->command_buffers[this->flight_fences_index], /*VkCommandBufferResetFlagBits*/ 0);
        /* callback */
        RenderResult render_result{};
        render_result.image_size = this->window_size;
        render_result.self = std::make_unique<RenderResult::Impl>();
        render_result.self->image = this->m_swapchain->images.at(this->swapchain_image_index);
        render_result.self->image_view = this->m_swapchain->image_views.at(this->swapchain_image_index);
        render_result.self->depth_image = this->m_swapchain->depth_image;
        render_result.self->depth_image_view = this->m_swapchain->depth_image_view;

        auto result = this->process(&render_result, delta);
        /* sumbit */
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

        VkPresentInfoKHR present_info{};
        present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        present_info.waitSemaphoreCount = 1;
        present_info.pWaitSemaphores = signal_semaphores;

        VkSwapchainKHR swapchains[] = {this->m_swapchain->swapchain};
        present_info.swapchainCount = 1;
        present_info.pSwapchains = swapchains;
        present_info.pImageIndices = &swapchain_image_index;
        

        /* notice: the graphic queue is not thread safety. */
        this->p_instance->threadSafetyVisit([this, submit_info, present_info](){
            if (vkQueueSubmit(this->p_instance->self->graphics_queue, 1, &submit_info, this->m_context->in_flight_fences[this->flight_fences_index]) != VK_SUCCESS)
                sendLog(this->p_instance->log, LogType::Error, "failed to submit draw command buffer!");
            if (vkQueuePresentKHR(this->p_instance->self->graphics_queue, &present_info) != VK_SUCCESS)
                sendLog(this->p_instance->log, LogType::Error, "failed to Present swapchain image!");
        }); 

        this->flight_fences_index = (this->flight_fences_index + 1) % flight_fences_counts;
        return result;
    }
}