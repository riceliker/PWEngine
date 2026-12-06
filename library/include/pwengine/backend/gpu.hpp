// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 riceliker and all contributors
#pragma once
#include "PWEngine/backend/window.hpp"
#include "PWEngine/format.hpp"
#include "PWEngine/math.hpp"
#include "PWEngine/backend/window.hpp"
#include "PWEngine/log.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include <variant>

#define FLIGHT_FENCE_COUNTS 3

/* -------------------------------------------------------------
 | ▒███████▓   ▓████████  ████████ ▒██  ███     ██  █████████ |
 | ▒██    ███  ▓██        ██▓      ▒██  ████▓   ██  ███       |
 | ▒██     ███ ▓████████  ██▓▒▒▒▒  ▒██  ██████  ██  ████████  |
 | ▒██     ███ ▓██        ███████  ▒██  ███ ▓██ ██  ███       |
 | ▒██    ███  ▓██        ██▓      ▒██  ███   ████  ███       |
 | ▒████████   ▓████████  ██▓      ▒██  ███    ███  █████████ |
---------------------------------------------------------------*/
namespace PWEngine::GPU 
{
    /* instance */
    class GPUInstance;
    /* allocator */
    class GPUImage; class GPUBindingBuffer; class GPUImageView;
    /* pipeline */
    struct RenderPipeline; struct ComputePipeline;
    /* binding */
    class BindingLayout; struct Binding;
    /* task */
    class IGPUTask; class GPUTask; class WindowTask; 
}

/*----------------------------------------------------------------------
 |  ▓███████▓  ░██████▓   █████████   ████    ████     ███░  █████████ |
 |  ▓██       ███    ███  ███    ███  ████░   ████    ▓████     ███    |
 |  ▓██▒▒▒▒▒ ░██      ███ ███    ███  ██ ██  ██ ██    ██ ███    ███    |
 |  ▓███████ ▒██      ███ █████████   ██ ███▒██ ██   ██░  ███   ███    |
 |  ▓██       ███    ███  ███    ███  ██  ████  ██  █████████   ███    |
 |  ▓██        ▒███████   ███    ▓██  ██   ██░  ██ ▒██     ███  ███    |
-----------------------------------------------------------------------*/
namespace PWEngine::GPU 
{
    enum class BufferFormat { i32, u32, f32, vec2, vec3, vec4, color };
    enum class ImageFormat { RGBA8_SRGB, RGB8_SRGB, RGBA8_UNORM, RGB8_UNORM, D_F32_S_U8 };
}

/*-------------------------------------------------------------------
 |  ███████  █████████  ████████   ███    ███   ░██████▒  █████████ |
 | ███   ███    ███     ██    ▓██  ███    ███  ███    ███    ███    |
 | ▒█████       ███     ██    ███  ███    ███ ░██            ███    |
 |     ▓████    ███     ████████   ███    ███ ▒██            ███    |
 | ██░    ██    ███     ██    ▓██  ███    ███  ███    ███    ███    |
 |  ███████     ███     ██     ██   ████████    ▒██████▓     ███    |
--------------------------------------------------------------------*/

namespace PWEngine::GPU
{
    struct GPUInstanceInfo{ bool is_debug; std::string application_name; Vec3<uint32_t> application_version; };

    /* pipeline */
    enum class DescriptorType { Uniform, Sampler, Storage };
    enum class ShaderType { Vertex, Fragment, Compute, VertexFragment, VertexCompute, FragmentCompute, VertexFragmentCompute };
    struct RenderShaderPath { std::string vertex_shader; std::string fragment_shader; };
    struct ShaderLayoutInfo { uint32_t binding_index; uint32_t binding_array_count; DescriptorType descriptor_type; ShaderType shader_type; };
    struct PushConstant { uint32_t offset; uint32_t size; ShaderType type;};
    struct VertexBinding { uint32_t binding; uint32_t size; };
    struct VertexInput { uint32_t binding; uint32_t location; uint32_t offset; enum class Type { u8, i32, f32 } type; enum class Length { vec2, vec3, vec4 } len; };
    enum class BlendOp { add, src_minus_dst, dst_minus_src, min, max };
    enum class BlendObject { zero, one, src_color, one_minus_src_color, dst_color, one_minus_dst_color, src_alpha, one_minus_src_alpha, dst_alpha, one_minus_dst_alpha, constant_color, one_minus_constant_color, constant_alpha, one_minus_constant_alpha, };
    struct ColorBlendOp { BlendOp color_op; BlendObject color_src; BlendObject color_dst; BlendOp alpha_op; BlendObject alpha_src; BlendObject alpha_dst; Vec4<bool> write_mask;};
    struct ColorBlend {std::vector<ColorBlendOp> op; Vec4<float> constant; };
    struct DepthStencilInfo { };
    struct RenderPipelineInfo {
        std::variant<std::vector<char>, std::vector<uint32_t>> vertex_shader_code;
        std::variant<std::vector<char>, std::vector<uint32_t>> fragment_shader_code;
        std::vector<VertexBinding> vertex_binding;
        std::vector<VertexInput> vertex_formats;
        std::vector<BindingLayout*> binding_layout;
        std::vector<PushConstant> push_constant_layout;
        enum class VertexTopology {Triangle_List, Triangle_Strip} topology;
        enum class CullMode {Front, Back, None} cull_mode;
        std::optional<ColorBlend> color_blend;
        std::optional<DepthStencilInfo> depth_stencil;
    };
    struct ComputePipelineInfo {
        std::variant<std::vector<char>, std::vector<uint32_t>> compute_shader_code;
        std::vector<BindingLayout*> binding_layout;
        std::vector<PushConstant> push_constant_layout;
    };
    /* memory */
    enum class BufferUsage : uint32_t
    {
        copy_src  = 1U << 0,
        copy_dst  = 1U << 1,
        vertex = 1U << 2,
        index  = 1U << 3,
        uniform = 1U << 4,
        storage = 1U << 5,
        command = 1U << 6,
    };
    using BufferUsageMask = BitFlags<BufferUsage>;
    enum class InputUintType { u8, u16, u32 };
    struct ImageInfo { Vec2<uint32_t> size; ImageFormat format; size_t depth; void* data;};
    
    /* binding */
    enum class GPUBindingDataType { uniform, storage };
    enum class BindingType { uniform, uniform_dynamic, uniform_texel, storage, storage_dynamic, storage_texel, image_sampler, sampled_image };
    struct BindingInfo { uint32_t binding_index; uint32_t binding_array_count; ShaderType shader_type; BindingType binding_type; };
}

/*-------------------------------------------------
 | ▒██     ██░ █████████ ░██  ███        ███████  |
 | ▒██     ██░    ███    ░██  ███       ██    ███ |
 | ▒██     ██░    ███    ░██  ███       █████▓    |
 | ▒██     ██░    ███    ░██  ███          ░█████ |
 |  ██░   ░██     ███    ░██  ███      ███     ██ |
 |   ███████      ███    ░██  █████████ ▒███████  |
--------------------------------------------------*/
namespace PWEngine::GPU 
{
    std::optional<std::variant<std::vector<char>, std::vector<uint32_t>>> compilerShader(const std::string& source, ShaderType type, const std::string& name);
    std::optional<std::variant<std::vector<char>, std::vector<uint32_t>>> openShader(std::string file_path);

}

/*------------------------------------------
 | ░██  ████     ████  ████████   ██▓      |
 | ░██  █████   █████  ███    ██  ██▓      |
 | ░██  ██████  ██▓██  ███   ░██  ██▓      |
 | ░██  ███ ██ ██ ▓██  ████████   ██▓      |
 | ░██  ███ ░████ ▓██  ███        ██▓      |
 | ░██  ███  ███  ▓██  ███        ████████ |
-------------------------------------------*/
namespace PWEngine::GPU
{   
/* --------- */
/* allocator */
/* --------- */
    struct IGPUBuffer
    {
        struct Impl;
        std::unique_ptr<Impl> self;
        GPUInstance* p_instance;
        IGPUBuffer();
    };

    struct GPULocalBuffer : public IGPUBuffer
    {
        GPULocalBuffer(GPUInstance* instance, BufferUsageMask usage, size_t size, void* data);
        GPULocalBuffer(IGPUBuffer* local_buffer, BufferUsageMask usage);
        ~GPULocalBuffer();
    };

    struct GPUBindingBuffer : public IGPUBuffer
    {
        void* map_pointer;
        GPUBindingBuffer(GPUInstance* instance, BufferUsageMask usage, size_t size);
        GPUBindingBuffer(IGPUBuffer* local_buffer, BufferUsageMask usage);
        ~GPUBindingBuffer();
    };

    struct GPUImage
    {
        GPUInstance* p_instance;
        struct Impl;
        std::unique_ptr<Impl> self;
        GPUImage(GPUInstance* instance, Format::Image* image, bool is_SRGB, bool is_use_mipmap);
        GPUImage(GPUInstance* instance, ImageInfo image_info, bool is_use_mipmap);
        ~GPUImage();
    };

    class GPUImageView
    {
    private:
        void createTextureView();
        void createTextureSampler();
    public:
        GPUImage* p_image;
        struct Impl;
        std::unique_ptr<Impl> self;
        GPUImageView(GPUImage* image);
        ~GPUImageView();
    };

/* -------- */
/* pipeline */
/* -------- */
    struct IPipeline
    {
        GPUInstance* p_instance;
        enum class PipelineType {Render, Compute} type;
        struct Impl;
        std::unique_ptr<Impl> self;
        IPipeline();
    };

    struct RenderPipeline : public IPipeline
    {
        void builder(RenderPipelineInfo info);
        /* Constructor */
        RenderPipeline(GPUInstance* instance, RenderPipelineInfo info);
        ~RenderPipeline();
    };

    struct ComputePipeline : public IPipeline
    {   
        void builder(ComputePipelineInfo info);
        /* Constructor */
        ComputePipeline(GPUInstance* instance, ComputePipelineInfo info);
        ~ComputePipeline();
    };

/* ------- */
/* binding */
/* ------- */
    class BindingLayout
    {
    private:
        void createPool();
        void createLayout();
    public:
        std::vector<BindingInfo> binding_infos;
        std::array<size_t, 8> binding_type_count;
        GPUInstance* p_instance;
        struct Impl;
        std::unique_ptr<Impl> self;
        BindingLayout(GPUInstance* instance, std::vector<BindingInfo> binding_info);
        std::unique_ptr<Binding> createBinding();
        ~BindingLayout();
    };  

    struct Binding
    {
        struct Impl;
        std::unique_ptr<Impl> self;
        BindingLayout* p_layout;
        Binding(BindingLayout* layout);
        ~Binding();
        void update(uint32_t start_offset, std::vector<std::variant<IGPUBuffer*, GPUImageView*>> objects);
    };

/* ---- */
/* task */
/* ---- */
    struct ComputeContext
    {
        struct Context;
        std::unique_ptr<Context> m_context;

        const uint32_t flight_fences_counts;
        uint32_t flight_fences_index = 0;
        GPUInstance* p_instance;

        ComputeContext(GPUInstance* instance);
        ComputeContext(GPUInstance* instance, uint32_t flight_fences_counts);
        virtual ~ComputeContext();

        void waitFence();
        void resetFence();
        void beginCommand();
        virtual void endCommand(); 

        void bindPipeline(IPipeline *pipeline);
        void bindDescriptor(IPipeline* pipeline, std::vector<Binding*> bindings);
        void bindConstant(IPipeline* pipeline, ShaderType type, Vec2<uint32_t> range, void* data);
        void dispatch(Vec3<uint32_t> group_size);
    };

    struct RenderResult
    {
        struct Impl;
        std::unique_ptr<Impl> self;
        Vec2<uint32_t> image_size;
        RenderResult();
        ~RenderResult();
    };

    struct RenderResultBuilder
    {
        GPUImage* p_image;
        std::unique_ptr<RenderResult> temp;
        const RenderResult* get();
        RenderResultBuilder(GPUImage* image, Vec2<uint32_t> image_size, bool is_depth);
        ~RenderResultBuilder();
    };

    struct RenderContext : public ComputeContext
    {
        RenderContext(GPUInstance* instance);
        RenderContext(GPUInstance* instance, size_t flight_fences_counts);
        void setViewPort(Vec2<int32_t> offset, Vec2<uint32_t> size, Vec2<float> depth_area);
        void setScissor(Vec2<int32_t> offset, Vec2<uint32_t> size);
        void beginRendering(RenderResult* result, std::optional<Vec4<float>> background_color, bool is_use_depth);
        void endRendering(RenderResult* result);
        void bindVertices(std::vector<IGPUBuffer*> buffers, std::vector<uint64_t> offset);
        void bindIndexs(IGPUBuffer* buffer, InputUintType size);
        void draw(Vec2<uint64_t> vertex_range, Vec2<uint64_t> instance_range);
    };

    struct WindowContext : public RenderContext, public Window::WindowProcess
    {
    private:
        void createSwapchain();
        void recreateSwapchain();
        bool process(double delta) override;
        Vec2<uint32_t> window_size;
        uint32_t swapchain_image_index = 0;
    public:
        struct Swapchain;
        std::unique_ptr<Swapchain> m_swapchain;
        WindowContext(PWEngine::Window::WindowManager* manager, GPUInstance* instance, uint32_t flight_fence_counts);
        ~WindowContext();
        virtual bool process(RenderResult* main_result, double delta) = 0;
        void endCommand() override;
    };


/* -------- */
/* instance */
/* -------- */
    class GPUInstance
    {
    private:
        void createCommandPool();
        void createInstance(GPUInstanceInfo info);
        void createDevice();
        std::timed_mutex visit_mtx;
        
        std::atomic<bool> is_stop = false;
        std::atomic<bool> is_use_sumbit = false;

        bool is_debug; 
    public:
        LogSystem* log;
        struct Impl;
        std::unique_ptr<Impl> self;
        GPUInstance(LogSystem* log, GPUInstanceInfo info);
        void waiteIdle();
        template<typename F> void threadSafetyVisit(F&& func)
        {
            std::unique_lock<std::timed_mutex> lk(this->visit_mtx, std::defer_lock);
            bool acquired = false;
            while (!acquired && !is_stop.load())
            {
                acquired = lk.try_lock_for(std::chrono::milliseconds(1));
                if (!acquired) continue;
                if (this->is_use_sumbit.load()) {
                    lk.unlock();
                    acquired = false;
                }
            }
            if (!acquired || is_stop.load()) return;

            this->is_use_sumbit = true; 
            func();
            this->is_use_sumbit = false;
        }
        ~GPUInstance();
    };

}

