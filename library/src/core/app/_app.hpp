// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 riceliker and all contributors

#pragma once
/* include library */
#include "PWEngineCore/backend/app.hpp"
#include <vector>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#if(__APPLE__)
#include <vulkan/vulkan_beta.h>
#endif
/* std library */
#include <cstddef>

namespace PWEngine::App
{

    struct WindowProcess::Swapchain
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