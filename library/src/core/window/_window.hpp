// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 riceliker and all contributors
#pragma once
#include "PWEngineCore/backend/window.hpp"
#define GLFW_INCLUDE_VULKAN
#include "GLFW/glfw3.h"

namespace PWEngine::Window
{
    struct WindowProcess::Window
    {
        GLFWwindow* window;
        GLFWcursor* cursor;
    };
}