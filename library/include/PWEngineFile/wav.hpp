// SPDX-License-Identifier: MIT
// Copyright (C) 2026 riceliker
/*
    The wheel of the Audio. I love made wheel.
    The WAV file is a no compress file. Store FCM data.
    This Library basic by C++20. 
    Notice: Broken file maybe make program breakdown. 
    DO NOT LOAD DISTRUST FILE.
*/
#pragma once
#include "bitstream.hpp"
#include "pwengine/format.hpp"
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace PWEngine::WAV 
{
    enum class ErrorCode
    {
        Okay = 0,
        CanNotOpenFile = 1,
        NotWavFile = 2,
        ErrorFormat = 3,
        DataLost = 4,
    };

    inline std::tuple<std::unique_ptr<Format::Audio>, ErrorCode> load(std::string path)
    {
        auto result = std::make_unique<Format::Audio>();

        ErrorCode err_code = ErrorCode::Okay;
        auto _file = PWEngineFile::BitStream::readBinaryFile(path);
        if (!_file.has_value()) 
            return std::make_tuple(std::move(result), ErrorCode::CanNotOpenFile);
        
        auto file = _file.value();
        if (file.size() < 52) 
            return std::make_tuple(std::move(result), ErrorCode::DataLost);

        auto ptr = file.data();
        /* RIFF header */
        uint32_t riff_header_number = PWEngineFile::BitStream::get32le(ptr);
        if (!PWEngineFile::BitStream::isBlock({'R', 'I', 'F', 'F'}, riff_header_number)) 
            return std::make_tuple(std::move(result), ErrorCode::NotWavFile);

        uint32_t chunk_size = PWEngineFile::BitStream::get32le(ptr);
        if (chunk_size < 4) 
            return std::make_tuple(std::move(result), ErrorCode::NotWavFile);

        uint32_t wav_number = PWEngineFile::BitStream::get32le(ptr);
        if (!PWEngineFile::BitStream::isBlock({'W', 'A', 'V', 'E'}, wav_number)) 

            return std::make_tuple(std::move(result), ErrorCode::NotWavFile);
        /* format chuck */
        uint32_t fmt_number = PWEngineFile::BitStream::get32le(ptr);
        if (!PWEngineFile::BitStream::isBlock({'f', 'm', 't', ' '}, fmt_number)) 
            return std::make_tuple(std::move(result), ErrorCode::ErrorFormat);

        uint32_t fmt_size = PWEngineFile::BitStream::get32le(ptr);
        if (fmt_size != 16 && fmt_size != 18 && fmt_size != 40) 
            return std::make_tuple(std::move(result), ErrorCode::ErrorFormat);

        uint16_t format_tag = PWEngineFile::BitStream::get16le(ptr);
        uint16_t channels = PWEngineFile::BitStream::get16le(ptr);
        uint32_t samples_per_second = PWEngineFile::BitStream::get32le(ptr);
        uint32_t average_bytes_per_second = PWEngineFile::BitStream::get32le(ptr);
        uint16_t block_align = PWEngineFile::BitStream::get16le(ptr);
        uint16_t bits_per_sample = PWEngineFile::BitStream::get16le(ptr);

        result->channels = channels;
        result->sample_rate = samples_per_second;
        result->bits_per_sample = bits_per_sample;

        uint16_t cb_size = 0;
        if (fmt_size > 16) {
            cb_size = PWEngineFile::BitStream::get16le(ptr);
        }
        uint16_t valid_bits_per_sample = 0;
        uint32_t channel_mask = 0;
        if (fmt_size > 18) {
            valid_bits_per_sample = PWEngineFile::BitStream::get16le(ptr);
            channel_mask = PWEngineFile::BitStream::get32le(ptr);


            //TODO : sub format
        }

        switch (format_tag) {
        case 0x0001:
            /* PCM */
        break;
        case 0x0003:
        break;
        case 0x0006:
        break;
        case 0x0007:
        break;
        case 0xFFFE:
        break;
        default:
            return std::make_tuple(std::move(result), ErrorCode::ErrorFormat);
        }

        /* if fact */
        uint32_t body_number = PWEngineFile::BitStream::get32le(ptr);
        uint32_t sample_length = 0;
        if (PWEngineFile::BitStream::isBlock({'f', 'a', 'c', 't'}, body_number)) {
            uint32_t fact_size = PWEngineFile::BitStream::get32le(ptr);
            //if (fact_size != 4) 
            //    return std::make_tuple(std::move(result), ErrorCode::ErrorFormat);

            uint32_t sample_length = PWEngineFile::BitStream::get32le(ptr);

            body_number = PWEngineFile::BitStream::get32le(ptr);
        }
        if (!PWEngineFile::BitStream::isBlock({'d', 'a', 't', 'a'}, body_number)) 
            return std::make_tuple(std::move(result), ErrorCode::ErrorFormat);

        uint32_t data_size = PWEngineFile::BitStream::get32le(ptr);

        result->total_samples = data_size / (channels + average_bytes_per_second);

        std::vector<uint8_t> pcm_data;
        pcm_data.resize(data_size);
        memcpy(pcm_data.data(), ptr, pcm_data.size());

        result->data = std::move(pcm_data);

        return std::make_tuple(std::move(result), ErrorCode::Okay);
    }
}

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