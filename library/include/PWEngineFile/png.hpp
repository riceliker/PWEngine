#pragma once
#include "bitstream.hpp"
#include "pwengine/format.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <vector>

namespace PWEngineFile::PNG
{
    struct PNGBlock
    {
        uint32_t len;
        enum class BlockType { IHDR, IDAT, IEND } type;
        std::vector<uint8_t> data;
        uint32_t crc;
    };

    enum class ErrorCode
    {
        Okay = 0,
        CanNotOpenFile = 1,
        NotPngFile = 2,
        NotSupportColorMap = 3,
        NotSupportGrayImage  = 4,
        NotSupportRGB5Image = 5,
        NotSupportThisPixelFormat = 6,
    };

    constexpr uint32_t char4tou32(std::array<char, 4> text) noexcept
    {
        uint32_t out = 0;
        out |= text[0] << (8 * 3);
        out |= text[1] << (8 * 2);
        out |= text[2] << (8 * 1);
        out |= text[3] << (8 * 0);
        return out;
    }

    inline std::optional<std::unique_ptr<PNGBlock>> readBlock(uint8_t* ptr, const uint8_t* end_ptr)
    {
        if (ptr + 10 > end_ptr) 
            return std::nullopt;
        uint32_t data_len = PWEngineFile::BitStream::get32be(ptr);
        uint32_t type_name = PWEngineFile::BitStream::get32be(ptr);
        PNGBlock::BlockType type;
        switch (type_name) 
        {
        case (char4tou32({'I', 'H', 'D', 'R'})):
            type = PNGBlock::BlockType::IHDR;
        break;
        case (char4tou32({'I', 'E', 'N', 'D'})):
            type = PNGBlock::BlockType::IEND;
        break;
        case (char4tou32({'I', 'D', 'A', 'T'})):
            type = PNGBlock::BlockType::IDAT;
        break;
        default:
            return std::nullopt;
        }
        if (ptr + data_len + 1 > end_ptr)
            return std::nullopt;
        std::vector<uint8_t> data;
        data.resize(data_len);
        memcpy(data.data(), ptr, data_len);
        ptr += data_len;
        uint32_t crc = PWEngineFile::BitStream::get32be(ptr);

        auto obj = std::make_unique<PNGBlock>();
        obj->len = data_len;
        obj->type = type;
        obj->data = std::move(data);
        obj->crc = crc;
        return obj;
    }

    inline std::tuple<std::unique_ptr<PWEngine::Format::Image>, ErrorCode> load(std::string path)
    {
        auto result = std::make_unique<PWEngine::Format::Image>();

        auto _file = PWEngineFile::BitStream::readBinaryFile(path);
        if (!_file.has_value()) {
            return std::make_tuple(std::move(result), ErrorCode::CanNotOpenFile);
        }
        auto file = _file.value();
        uint8_t* ptr = file.data();
        const uint8_t* end_ptr = ptr + file.size();

        /* header */
        bool magic_number_is_png = false;
        magic_number_is_png = magic_number_is_png || PWEngineFile::BitStream::get8(ptr) == 0x89;
        magic_number_is_png = magic_number_is_png || PWEngineFile::BitStream::get8(ptr) == 0x50;
        magic_number_is_png = magic_number_is_png || PWEngineFile::BitStream::get8(ptr) == 0x4E;
        magic_number_is_png = magic_number_is_png || PWEngineFile::BitStream::get8(ptr) == 0x47;
        magic_number_is_png = magic_number_is_png || PWEngineFile::BitStream::get8(ptr) == 0x0D;
        magic_number_is_png = magic_number_is_png || PWEngineFile::BitStream::get8(ptr) == 0x0A;
        magic_number_is_png = magic_number_is_png || PWEngineFile::BitStream::get8(ptr) == 0x1A;
        magic_number_is_png = magic_number_is_png || PWEngineFile::BitStream::get8(ptr) == 0x89;
        if (!magic_number_is_png) {
            return std::make_tuple(std::move(result), ErrorCode::NotPngFile);
        }

        /* first IHDR */
        uint32_t IHDR_block_size = PWEngineFile::BitStream::get32be(ptr);
        if (IHDR_block_size != 13) {
            return std::make_tuple(std::move(result), ErrorCode::NotPngFile);
        }
        auto _header = readBlock(ptr, end_ptr);
        if (!_header.has_value()) {
            return std::make_tuple(std::move(result), ErrorCode::NotPngFile);
        }  
        auto header = std::move(_header.value());

        uint8_t* header_data_ptr = header->data.data();
        uint32_t width = PWEngineFile::BitStream::get32be(header_data_ptr);
        uint32_t height = PWEngineFile::BitStream::get32be(header_data_ptr);
        uint8_t bit_depth = PWEngineFile::BitStream::get8(header_data_ptr);
        uint8_t color_type = PWEngineFile::BitStream::get8(header_data_ptr);
        uint8_t compression = PWEngineFile::BitStream::get8(header_data_ptr);
        uint8_t filter_method = PWEngineFile::BitStream::get8(header_data_ptr);  
        uint8_t interlace = PWEngineFile::BitStream::get8(header_data_ptr);

        /* second get zlib data */
        std::vector<uint8_t> zlib_data;
        PNGBlock::BlockType type;
        while (type != PNGBlock::BlockType::IEND) {
            auto _block = readBlock(ptr, end_ptr);
            if (!_block.has_value()) {
                return std::make_tuple(std::move(result), ErrorCode::NotPngFile);
            }  
            auto block = std::move(_block.value());
            if (block->type != PNGBlock::BlockType::IDAT)
                continue;
            
            zlib_data.resize(zlib_data.size() + block->len);
            memcpy(zlib_data.data() - block->len , block->data.data(), block->len);
        } 
        uint8_t* zlib_ptr = zlib_data.data();
        uint8_t zlib_cmf = PWEngineFile::BitStream::get8(zlib_ptr);
        uint8_t zlib_flg = PWEngineFile::BitStream::get8(zlib_ptr);

        uint32_t zlib_scan_width = 1U << (((zlib_cmf >> 4) & 0x0F) + 8);

    }
}
