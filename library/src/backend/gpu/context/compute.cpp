#include "PWEngineBackend/gpu.hpp"
#include "../descriptor/_descriptor.hpp"
#include "../pipeline/_pipeline.hpp"
#include "_context.hpp"
#include <cstdint>
#include <memory>
#include <vector>

namespace PWEngine::GPU
{
    ComputeContext::ComputeContext(GPUInstance* instance, uint32_t max_flight_fences) : PWEngine::GPU::IContext(instance, max_flight_fences)
    {
    }

    

    void ComputeContext::bindPipeline(IPipeline *pipeline)
    {
        switch (pipeline->type) 
        {
        case IPipeline::PipelineType::Render:
            vkCmdBindPipeline(this->m_context->command_buffers[this->flight_fences_index], VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->self->pipeline);
        break;
        case IPipeline::PipelineType::Compute:
            vkCmdBindPipeline(this->m_context->command_buffers[this->flight_fences_index], VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->self->pipeline);
        break;
        }
    }

    void ComputeContext::bindDescriptor(IPipeline* pipeline, std::vector<DescriptorSet*> bindings)
    {
        std::vector<VkDescriptorSet> descriptor_sets_list;
        for (const auto& binding : bindings)
        {
            descriptor_sets_list.push_back(binding->self->layout);
        }
        switch (pipeline->type) 
        {
        case IPipeline::PipelineType::Render:
            vkCmdBindDescriptorSets(this->m_context->command_buffers[this->flight_fences_index], VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->self->pipeline_layout, 0, descriptor_sets_list.size(), descriptor_sets_list.data(), 0, nullptr);
        break;
        case IPipeline::PipelineType::Compute:
            vkCmdBindDescriptorSets(this->m_context->command_buffers[this->flight_fences_index], VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->self->pipeline_layout, 0, descriptor_sets_list.size(), descriptor_sets_list.data(), 0, nullptr);
        break;
        }
        
    }

    void ComputeContext::bindConstant(IPipeline* pipeline, ShaderType type, Size2<uint32_t> range, void* data)
    {
        VkShaderStageFlags stage;
        switch (type) 
        {
        case ShaderType::Vertex:
            stage = VK_SHADER_STAGE_VERTEX_BIT;
        break;
        case ShaderType::Fragment:
            stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        break;
        case ShaderType::Compute:
            stage = VK_SHADER_STAGE_COMPUTE_BIT;
        break;
        case ShaderType::VertexFragment:
            stage = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        break;
        case ShaderType::VertexCompute:
            stage = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT;
        break;
        case ShaderType::FragmentCompute:
            stage = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        break;
        case ShaderType::VertexFragmentCompute:
            stage = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        break;
        }
        vkCmdPushConstants(this->m_context->command_buffers[this->flight_fences_index], pipeline->self->pipeline_layout, stage, range.x, range.y, data);
    }

    void ComputeContext::dispatch(Size3<uint32_t> group_size)
    {
        vkCmdDispatch(this->m_context->command_buffers[this->flight_fences_index], group_size.x, group_size.y, group_size.z);
    }
}