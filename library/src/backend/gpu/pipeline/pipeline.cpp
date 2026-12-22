#include "PWEngineBackend/gpu.hpp"
#include "_pipeline.hpp"
#include <memory>
#include <optional>

namespace PWEngine::GPU
{
    IPipeline::IPipeline(GPUInstance* instance) : self(std::make_unique<Impl>())
    {
        this->p_instance = instance;
    }

    std::optional<VkShaderModule> createShaderModule(std::vector<uint32_t> code, VkDevice device) 
    {
        VkShaderModuleCreateInfo create_info{};
        create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        create_info.codeSize = 4 * code.size();
        create_info.pCode = code.data();
        
        VkShaderModule shader_module;
        if (vkCreateShaderModule(device, &create_info, nullptr, &shader_module) != VK_SUCCESS) {
            return std::nullopt;
        }   

        return shader_module;
    }
}
