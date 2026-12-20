// SPDX-License-Identifier: MIT
// Copyright (C) 2026 riceliker and all contributors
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
#include "PWEngineFile/tinf.hpp"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include <fstream>
#include <array>

namespace PWEngine::Image 
{
    
    struct Image
    {
        std::vector<uint8_t> data;
        uint16_t width;
        uint16_t height;
        uint8_t depth;
    };

    inline std::unique_ptr<Image> loadTGA(std::string path, std::string& err_msg);
    inline std::unique_ptr<Image> loadPNG(std::string path, std::string& err_msg);
    inline std::unique_ptr<Image> load(std::string path, std::string& err_msg)
    {
        std::filesystem::path file_path(path);
        std::error_code ec;

        if (!std::filesystem::is_regular_file(file_path, ec) || ec) {
            err_msg = "The path is not a file:" + path + ".";
            return std::make_unique<Image>();
        }

        std::string ext = file_path.extension().string();
        if (!ext.empty() && ext.front() == '.') {
            ext.erase(ext.begin());
        }
        
        if (ext == ".tga") {
            return std::move(loadTGA(path, err_msg));
        } else if (ext == ".png") {
            return std::move(loadPNG(path, err_msg));
        } else {
            err_msg = "File not support:" + path + ".";
            return std::make_unique<Image>();
        }
    }
    
    /*------------------------------------------
    | ░██  ████     ████  ████████   ██▓      |
    | ░██  █████   █████  ███    ██  ██▓      |
    | ░██  ██████  ██▓██  ███   ░██  ██▓      |
    | ░██  ███ ██ ██ ▓██  ████████   ██▓      |
    | ░██  ███ ░████ ▓██  ███        ██▓      |
    | ░██  ███  ███  ▓██  ███        ████████ |
    -------------------------------------------*/

    struct Color 
    {
        uint8_t r; uint8_t g; uint8_t b; uint8_t a;
    };

    ////////////////
    /// bit tool ///
    ////////////////

    static inline uint8_t get8(uint8_t*& ptr)
    {
        return *ptr++;
    }

    static inline uint16_t get16le(uint8_t*& ptr)
    {
        uint16_t out = 0;
        out |= *(ptr++) << (8 * 0);
        out |= *(ptr++) << (8 * 1);
        return out;
    }

    static inline uint32_t get32le(uint8_t*& ptr)
    {
        uint32_t out = 0;
        out |= *(ptr++) << (8 * 0);
        out |= *(ptr++) << (8 * 1);
        out |= *(ptr++) << (8 * 2);
        out |= *(ptr++) << (8 * 3);
        return out;
    }

    static inline uint32_t get32be(uint8_t*& ptr)
    {
        uint32_t out = 0;
        out |= *(ptr++) << (8 * 3);
        out |= *(ptr++) << (8 * 2);
        out |= *(ptr++) << (8 * 1);
        out |= *(ptr++) << (8 * 0);
        return out;
    }

    static inline bool isBlock(std::array<uint8_t, 4> text, uint32_t input)
    {
        uint32_t out = 0;
        out |= text[0] << (8 * 0);
        out |= text[1] << (8 * 1);
        out |= text[2] << (8 * 2);
        out |= text[3] << (8 * 3);

        return input == out;
    }

    /////////////////
    /// TGA Image ///
    /////////////////
    inline std::unique_ptr<Image> loadTGA(std::string path, std::string& err_msg)
    {
        auto result = std::make_unique<Image>();

        /* 1. read file */
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            err_msg = "File not found: " + path + ".";
            return std::move(result);
        }
        std::streamsize file_uint8_ts = file.tellg();
        file.seekg(0, std::ios::beg);
        std::vector<uint8_t> buffer(static_cast<size_t>(file_uint8_ts));
        if (!file.read(reinterpret_cast<char*>(buffer.data()), file_uint8_ts)) {
            err_msg = "Can not open file: " + path + ".";
            return std::move(result);
        }
        
        /* 2. header */
        if (buffer.size() < 18) {
            err_msg = "Not tga file: " + path + ".";
            return std::move(result);
        }
        
        auto ptr = buffer.data();
        uint8_t id_length = get8(ptr);
        uint8_t color_map_type = get8(ptr);
        uint8_t image_type = get8(ptr);
        uint16_t color_map_origin = get16le(ptr);
        uint16_t color_map_length = get16le(ptr);
        uint8_t color_max_depth = get8(ptr);
        uint16_t x_origin = get16le(ptr);
        uint16_t y_origin = get16le(ptr);
        uint16_t width  = get16le(ptr);
        uint16_t height = get16le(ptr);
        uint8_t pixel_depth = get8(ptr);
        uint8_t image_descriptor = get8(ptr);

        bool start_direct = (image_descriptor & (1u << 5)) != 0;

        /* 3. get pixel depth */
        if (color_map_type == 1) {
            err_msg = "Not support color map: " + path + ".";
            return std::move(result);
        } else  {
            std::vector<Color> pixels;
            switch (pixel_depth) 
            {
            case 8:
                err_msg = "Not support gray map: " + path + ".";
                return std::move(result);
            case 16:
                err_msg = "Not support RGB5 map: " + path + ".";
                return std::move(result);
            case 24:
                for (size_t i = 0; i < width * height; ++i) {
                    uint8_t b = get8(ptr);
                    uint8_t g = get8(ptr);
                    uint8_t r = get8(ptr);
                    uint8_t a = 255;
                    pixels.emplace_back(Color{r, g, b, a});
                }
            break;
            case 32:
                for (size_t i = 0; i < width * height; ++i) {
                    uint8_t b = get8(ptr);
                    uint8_t g = get8(ptr);
                    uint8_t r = get8(ptr);
                    uint8_t a = get8(ptr);
                    pixels.emplace_back(Color{r, g, b, a});
                }
            break;
            default:
                err_msg = "Uknown pixel depth: " + path + ".";
                return std::move(result);
            }
            /* 4. direction */
            if (!start_direct) {
                for(size_t y = 0; y < height / 2; y++) {
                    size_t y2 = height - 1 - y;
                    for(size_t x = 0; x < width; x++) {
                        std::swap(
                            pixels[y * width + x],
                            pixels[y2 * width + x]
                        );
                    }
                }
            }

            /* 5. write */
            result->data.resize(pixels.size() * sizeof(Color));
            memcpy(result->data.data(), pixels.data(), result->data.size());

            result->width = width;
            result->height = height;
            result->depth = pixel_depth;

            return std::move(result);
        }   
    }

    inline void saveTGA(const std::string& path, Image* image)
    {
        auto result = std::make_unique<Image>();

        if (image->width > 65535 || image->height > 65535) {
            return;
        }

        const uint16_t width  = image->width;
        const uint16_t height = image->height;
        const size_t pixel_count = static_cast<size_t>(width) * height;

        if (image->data.size() != pixel_count * sizeof(Color)) {
            return;
        }

        std::vector<uint8_t> buffer;
        buffer.reserve(18 + pixel_count * 4);

        auto put16le = [&](uint16_t value) {
            buffer.push_back(static_cast<uint8_t>(value & 0xFF));
            buffer.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
        };

        buffer.push_back(0);
        buffer.push_back(0);
        buffer.push_back(2);
        buffer.push_back(static_cast<uint8_t>(0 & 0xFF));
        buffer.push_back(static_cast<uint8_t>((0 >> 8) & 0xFF));
        buffer.push_back(static_cast<uint8_t>(0 & 0xFF));
        buffer.push_back(static_cast<uint8_t>((0 >> 8) & 0xFF));
        buffer.push_back(0);
        buffer.push_back(static_cast<uint8_t>(0 & 0xFF));
        buffer.push_back(static_cast<uint8_t>((0 >> 8) & 0xFF));
        buffer.push_back(static_cast<uint8_t>(0 & 0xFF));
        buffer.push_back(static_cast<uint8_t>((0 >> 8) & 0xFF));
        buffer.push_back(static_cast<uint8_t>(width & 0xFF));
        buffer.push_back(static_cast<uint8_t>((width >> 8) & 0xFF));
        buffer.push_back(static_cast<uint8_t>(height & 0xFF));
        buffer.push_back(static_cast<uint8_t>((height >> 8) & 0xFF));
        buffer.push_back(32);
        buffer.push_back(0x28);

        const Color* pixels = reinterpret_cast<const Color*>(image->data.data());

        for (size_t i = 0; i < pixel_count; ++i) {
            buffer.push_back(pixels[i].b);
            buffer.push_back(pixels[i].g);
            buffer.push_back(pixels[i].r);
            buffer.push_back(pixels[i].a);
        }

        std::ofstream file(path, std::ios::binary);
        if (file.is_open()) {
            file.write(reinterpret_cast<const char*>(buffer.data()),
                static_cast<std::streamsize>(buffer.size()));
        }
    }

    /////////////////
    /// PNG Image ///
    /////////////////


    constexpr uint32_t char4tou32(std::array<char, 4> text) noexcept
    {
        uint32_t out = 0;
        out |= text[0] << (8 * 3);
        out |= text[1] << (8 * 2);
        out |= text[2] << (8 * 1);
        out |= text[3] << (8 * 0);
        return out;
    }

    inline std::unique_ptr<Image> loadPNG(std::string path, std::string& err_msg)
    {
        auto result = std::make_unique<Image>();

        /* 1. read file */
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            err_msg = "File not found: " + path + ".";
            return std::move(result);
        }
        std::streamsize file_uint8_ts = file.tellg();
        file.seekg(0, std::ios::beg);
        std::vector<uint8_t> buffer(static_cast<size_t>(file_uint8_ts));
        if (!file.read(reinterpret_cast<char*>(buffer.data()), file_uint8_ts)) {
            err_msg = "Can not open file: " + path + ".";
            return std::move(result);
        }
        uint8_t* ptr = buffer.data();
        uint32_t total_length = buffer.size();

        /* 2. header */
        if (total_length < 32) {
            err_msg = "Not png file: " + path + ".";
            return std::move(result);
        }
        if (isBlock({0x89, 'P', 'N', 'G'}, get32le(ptr)) &&
        isBlock({0x0D, 0x0A, 0x1A, 0x89}, get32le(ptr)) ) {
            err_msg = "Not png file: " + path + ".";
            return std::move(result);
        }
        total_length -= 8;
        /* first IHDR */
        uint32_t IHDR_block_size = get32be(ptr);
        if (IHDR_block_size != 13) {
            err_msg = "The header of png file is broken: " + path + ".";
            return std::move(result);
        }
    
        if (!isBlock({'I', 'H', 'D', 'R'}, get32le(ptr))) {
            err_msg = "The header of png file is not IHDR: " + path + ".";
            return std::move(result);
        }

        total_length -= 12;
        if (total_length < 13) {
            err_msg = "The header of png file is too short: " + path + ".";
            return std::move(result);
        }

        std::vector<uint8_t> header_data;
        header_data.resize(13);
        memcpy(header_data.data(), ptr, 13);
        ptr += 13;
        uint32_t crc = get32be(ptr);

        uint8_t* header_data_ptr = header_data.data();
        uint32_t width = get32be(header_data_ptr);
        uint32_t height = get32be(header_data_ptr);
        uint8_t bit_depth = get8(header_data_ptr);
        uint8_t color_type = get8(header_data_ptr);
        uint8_t compression = get8(header_data_ptr);
        uint8_t filter_method = get8(header_data_ptr);  
        uint8_t interlace = get8(header_data_ptr);

        uint8_t channels;
        switch (color_type) {
            case 0:
                channels = 1;
            break;
            case 2:
                channels = 3;
            break;
            case 3:
                channels = 1;
            break;
            case 4:
                channels = 2;
            break;
            case 6:
                channels = 4;
            break;
            default:
                err_msg = "Error channels code: " + path + ".";
                return std::move(result);
        }

        /* 3. get zlib data */
        std::vector<uint8_t> zlib_data;
        while (true) {
            uint32_t block_len = get32be(ptr);
            uint32_t block_type_number = get32le(ptr);
            if (isBlock({'I', 'E', 'N', 'D'}, block_type_number)) {
                break;
            } else if (isBlock({'I', 'D', 'A', 'T'}, block_type_number)){
                std::vector<uint8_t> block_data;
                block_data.resize(block_len);
                memcpy(block_data.data(), ptr, block_len);
                ptr += block_len;
                uint32_t crc = get32be(ptr);

                zlib_data.insert(zlib_data.end(), block_data.begin(), block_data.end());

            } else {
                ptr += block_len + 4;
            }
        } 

        /* 4. inflate zlib data*/
        uint32_t row_data_uint8_ts = (width * bit_depth * channels + 7) / 8;
        uint32_t row_total = 1 + row_data_uint8_ts;
        uint32_t except = uint64_t(height) * row_total;
        std::vector<uint8_t> inflate_data(except);
        uint32_t inflate_data_size = except;
        
        auto res = PWEngineFile::Tinf::zlib_uncompress(inflate_data.data(), &inflate_data_size, zlib_data.data(), zlib_data.size());
        if (res != 0) {
            err_msg = "Can not uncompress zlib data: " + path + ". Tinf Code:" + std::to_string(res) + ".";
            return std::move(result);
        }

        /* 5. filter data */
        std::vector<uint8_t> prev(row_data_uint8_ts, 0);
        std::vector<uint8_t> cur(row_data_uint8_ts, 0);

        for (uint32_t y = 0; y < height; ++y)
        {
            uint32_t start = y * row_total;
            uint8_t filter = inflate_data.at(start);
            const uint8_t* src = inflate_data.data() + start + 1;

            for (uint32_t i = 0; i < row_data_uint8_ts; i++)
            {
                cur[i] = src[i];
            }

            auto paeth = [](uint8_t a, uint8_t b, uint8_t c) -> uint8_t
            {
                int ia = a;
                int ib = b;
                int ic = c;
                int p = ia + ib - ic;
                int pa = std::abs(p - ia);
                int pb = std::abs(p - ib);
                int pc = std::abs(p - ic);
                if (pa <= pb && pa <= pc) return a;
                if (pb <= pc) return b;
                return c;
            };

            const int bpp = 4; // RGBA

            for (uint32_t i = 0; i < row_data_uint8_ts; ++i) {
                uint8_t left = 0;
                uint8_t up = prev[i];
                uint8_t up_left = 0;

                if (i >= bpp) {
                    left = cur[i - bpp];
                    up_left = prev[i - bpp];
                }

                uint8_t f = cur[i];
                switch(filter) {
                case 0: // None
                    cur[i] = f;
                break;
                case 1: // Sub
                    cur[i] = f + left;
                break;
                case 2: // Up
                    cur[i] = f + up;
                break;
                case 3: // Average
                    cur[i] = f + ((static_cast<int>(left)+up)/2);
                break;
                case 4: // Paeth
                    cur[i] = f + paeth(left, up, up_left);
                break;
                default:
                    err_msg = "Unknown filter code: " + path + ".";
                    return std::move(result);
                }
            }
            result->data.insert(result->data.end(), cur.begin(), cur.end());

            prev.swap(cur);
        }
        result->width = width;
        result->height = height;
        result->depth = bit_depth * 4;
        return std::move(result);
    }
}