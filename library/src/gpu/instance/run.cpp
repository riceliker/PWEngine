#include "_instance.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <string>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace PWEngine::GPU 
{   
    void GPUInstance::waiteIdle()
    {
        vkDeviceWaitIdle(this->self->device);
    }
}