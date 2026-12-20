#pragma once
#include "PWEngine/math.hpp"
#include "PWEngineFile/bitstream.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <tuple>
#include <vector>
#include <span>

#define NANO_VOCAB   256
#define NANO_SEQ     48
#define EMBEDDING    32
#define NANO_HEADS   4
#define NANO_HEADDIM 8
#define NANO_LAYERS  3
#define NANO_FFN     96

#define GELU_LUT_N    161
#define GELU_LUT_LO   (-8.0f)
#define GELU_LUT_STEP (0.1f)

class Tensor
{
private:
    int8_t *data;   // [rows, cols]（torch Linear weight）
    PWEngine::Size2<uint16_t> shape;
    float scale;
public:
    std::span<int8_t> getRow(uint16_t index)
    {
        return std::span<int8_t> {data + index * this->shape.y, this->shape.y};
    }
    void gemm(std::span<int8_t> row, std::optional<std::span<float>> bias, float *out)
    {
        for (int j = 0; j < (int)this->shape.x; j++) {
            const int8_t *wr = this->data + (uint32_t)j * this->shape.y;
            int32_t acc = 0;
            for (int c = 0; c < (int)this->shape.y; c++)
                acc += (int32_t)row[c] * (int32_t)wr[c];
            float y = (float)acc * row.size() * this->scale;
            out[j] = (bias.has_value()) ? y + bias.value()[j] : y;
        }
    }

};

/// @brief
/// quantum the float list to int8_t list. 
/// @return scale value
inline float quantum(std::span<float> input, std::span<int8_t> output)
{
    float amax = 0.0f;
    for (int i = 0; i < input.size(); i++) 
    {
        float a = fabsf(input[i]);
        if (a > amax) amax = a;
    }
    if (amax < 1e-12f) amax = 1e-12f;
    float inv = 127.0f / amax;
    for (int i = 0; i < input.size(); i++) 
    {
        float v = input[i] * inv;
        int32_t iv = (int32_t)(fabsf(v) + 0.5f);
        if (iv > 127) iv = 127;
        output[i] = (int8_t)(v < 0.0f ? -iv : iv);
    }
    return amax / 127.0f;
}

inline void layerNorm(const float *x, const float *w, const float *b, float *y)
{
    float mean = 0.0f;
    for (int i = 0; i < EMBEDDING; i++) mean += x[i];
    mean /= (float)EMBEDDING;
    float auto = 0.0f;
    for (int i = 0; i < EMBEDDING; i++) 
    {
        float d = x[i] - mean;
        auto += d * d;
    }
    auto /= (float)EMBEDDING;
    float rstd = 1.0f / sqrtf(auto + 1e-5f);
    for (int i = 0; i < EMBEDDING; i++)
        y[i] = (x[i] - mean) * rstd * w[i] + b[i];
}

class GELU
{
private:
    std::vector<float> lut;
public:
    GELU() 
    {
        auto file = PWEngine::BitStream::readBinaryFile("./assets/nano_chat/gelu_lut.bin").value();
        lut.resize(file.size() / sizeof(float));
        std::memcpy(lut.data(), file.data(), lut.size() * sizeof(float));
    }
}

// static float gelu_fast(float x)
// {
//     const float hi = GELU_LUT_LO + (float)(GELU_LUT_N - 1) * GELU_LUT_STEP;
//     if (x <= GELU_LUT_LO) return nano_gelu_lut[0];
//     if (x >= hi) return nano_gelu_lut[GELU_LUT_N - 1] + (x - hi);
//     float t = (x - GELU_LUT_LO) * (1.0f / GELU_LUT_STEP);
//     int i = (int)t;
//     float f = t - (float)i;
//     return nano_gelu_lut[i] + (nano_gelu_lut[i + 1] - nano_gelu_lut[i]) * f;
// }

