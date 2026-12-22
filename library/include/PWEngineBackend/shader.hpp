#pragma once

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace PWEngine::Shader
{
    enum class ShaderType
    {
        Vertex, Fragment, Compute
    };

    std::optional<std::vector<uint32_t>> compilerShader(const std::string& source, ShaderType type, const std::string& name);
    void saveShader(std::string path, std::vector<uint32_t> code);
    std::optional<std::vector<uint32_t>> openShader(std::string file_path);
    
}