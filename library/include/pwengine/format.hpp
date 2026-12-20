// SPDX-License-Identifier: MIT
// Copyright (C) 2026 riceliker
/*
MIT License 

Copyright (c) 2026 riceliker

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#pragma once

#include "PWEngine/math.hpp"

#include <cstdint>
#include <vector>

namespace PWEngine::Format 
{
    struct Audio
    {
        uint32_t channels;
        uint32_t sample_rate;
        uint32_t total_samples;
        uint32_t bits_per_sample;
        std::vector<uint8_t> data;
    };


    struct Vertex3D
    {    
        Vec3 position;
        Vec3 normal;
        Vec2 uv;
    };

    // struct Mesh3D
    // {
    //     std::vector<Vertex3D> vertices;
    //     std::vector<uint32_t> indices;
    //     Image albedo;
    //     Image metal_rough;
    //     Image normal;
    //     Image occlusion;
    //     Image emissive;

    //     Vec4 albedo_factor;
    //     Vec2 metal_rough_factor;
    //     Vec3 emissive_factor;
        
    // };

    struct Model3D
    {
        std::vector<Vertex3D> vertices;
        std::vector<uint32_t> indices;
    };
}