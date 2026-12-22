//SPDX-License-Identifier: LGPL-3.0-or-later
//Copyright (C) 2026 riceliker and all contributors

#pragma once
#include "PWEngine/math.hpp"

#include "PWEngineBackend/gpu.hpp"
#include "PWEngineBackend/window.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace PWEngine::App 
{
    struct WindowProcess : public GPU::RenderContext, public Window::Window
    {
    private:
        void createSwapchain();
        void recreateSwapchain();
        bool process(double delta) override;
        Size2<uint32_t> window_size;
        uint32_t swapchain_image_index = 0;
    public:
        struct Swapchain;
        std::unique_ptr<Swapchain> m_swapchain;
        WindowProcess(PWEngine::Window::WindowManager* manager, GPU::GPUInstance* instance, uint32_t flight_fence_counts);
        ~WindowProcess();
        uint32_t getMaxFlightFences() override;
        virtual bool process(GPU::RenderResult* main_result, double delta) = 0;
        void endCommand() override;
    };

    
}