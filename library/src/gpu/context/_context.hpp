// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 riceliker and all contributors

#pragma once
/* include library */
#include "pwengine/backend/gpu.hpp"
#include <vector>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#if(__APPLE__)
#include <vulkan/vulkan_beta.h>
#endif
/* std library */
#include <cstddef>

namespace PWEngine::GPU
{
    struct ComputeContext::Context
    {
        std::vector<VkFence> in_flight_fences;
        std::vector<VkSemaphore> wait_semaphores;
        std::vector<VkSemaphore> signal_semaphores;

        VkCommandPool command_pool;
        std::vector<VkCommandBuffer> command_buffers;
    };

    struct RenderResult::Impl
    {
        VkImage image;
        VkImageView image_view;

        VkImage depth_image;
        VkDeviceMemory depth_memory;
        VkImageView depth_image_view;
    };

    struct WindowContext::Swapchain
    {   
        VkSurfaceKHR surface;
        VkSwapchainKHR swapchain;

        std::vector<VkImage> images;
        std::vector<VkImageView> image_views;

        VkImage depth_image;
        VkDeviceMemory depth_memory;
        VkImageView depth_image_view;
    };
}