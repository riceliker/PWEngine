// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 riceliker and all contributors

#pragma once
/* include library */
#include <vulkan/vulkan.h>
#if(__APPLE__)
#include <vulkan/vulkan_beta.h>
#endif
/* header */
#include "PWEngineBackend/gpu.hpp"
/* std library */

namespace PWEngine::GPU
{
    struct IPipeline::Impl
    {
        VkPipelineLayout pipeline_layout;
        VkPipeline pipeline;
    };

    std::optional<VkShaderModule> createShaderModule(std::vector<uint32_t> code, VkDevice device);
}