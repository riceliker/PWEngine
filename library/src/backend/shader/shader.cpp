#include <shaderc/shaderc.hpp>

#include "PWEngineBackend/shader.hpp"
#include "fstream"

namespace PWEngine::Shader 
{
    std::optional<std::vector<uint32_t>> openShader(std::string file_path)
    {
        std::ifstream file(file_path, std::ios::ate | std::ios::binary);

        if (!file.is_open()) 
        {
            return std::nullopt;
        }

        size_t fileSize = (size_t) file.tellg();
        std::vector<char> buffer(fileSize);

        file.seekg(0);
        file.read(buffer.data(), fileSize);

        file.close();

        if (buffer.size() % sizeof(uint32_t) != 0)
            return std::nullopt;

        std::vector<uint32_t> spv(buffer.size() / sizeof(uint32_t));
        std::memcpy(spv.data(), buffer.data(), buffer.size());

        return spv;
    }

    std::optional<std::vector<uint32_t>> compilerShader(const std::string& source, ShaderType type, const std::string& name)
    {
        shaderc::Compiler compiler;
        shaderc::CompileOptions options;

        options.SetOptimizationLevel(shaderc_optimization_level_performance);
        options.SetTargetEnvironment(shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_4);
        options.SetSourceLanguage(shaderc_source_language_glsl);

        shaderc_shader_kind kind;
        switch (type)
        {
        case ShaderType::Vertex:
            kind = shaderc_glsl_vertex_shader;
        break;
        case ShaderType::Fragment:
            kind = shaderc_glsl_fragment_shader;
        break;
        case ShaderType::Compute:
            kind = shaderc_glsl_compute_shader;
        break;
        default:
            return std::nullopt;
        }
    
        const shaderc::SpvCompilationResult result = compiler.CompileGlslToSpv(source, kind, name.c_str(), options);

        if (result.GetCompilationStatus() != shaderc_compilation_status_success) 
        {
            return std::nullopt;
        }

        std::vector<uint32_t> spv = {result.begin(), result.end()};

        return spv;
    }
}