// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 riceliker and all contributors

#pragma once
#include "PWEngineCore/backend/gpu.hpp"
#include <vulkan/vulkan.h>

namespace PWEngine::GPU
{
    struct DescriptorLayout::Impl
    {
        VkDescriptorPool descriptor_pool;
        VkDescriptorSetLayout descriptor_set_layout;
    };

    struct DescriptorSet::Impl
    {
        VkDescriptorSet layout;
    };
}