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
/*
    The library will inflate binary data. And it basic on C++17.
    Independent implementation of zlib decompression, compliant with RFC1950 and RFC1951.
    Supports all three Deflate block types: 
        1. uncompressed blocks, 
        2. fixed Huffman blocks,
        3. dynamic Huffman blocks.

    DO NOT LOAD DISTRUST FILE.
*/

#pragma once
#include "bitstream.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <tuple>
#include <vector>
#include <array>

namespace PWEngineFile::Inflate 
{
    const std::vector<uint8_t> fix_huffman_distance = std::vector<uint8_t>(32, 5);

    const std::vector<uint16_t> length_base = {
        3,4,5,6,7,8,9,10,
        11,13,15,17,19,23,27,31,
        35,43,51,59,67,83,99,115,
        131,163,195,227,258
    };
    const std::vector<uint8_t> length_extra = {
        0,0,0,0,0,0,0,0,
        1,1,1,1,2,2,2,2,
        3,3,3,3,4,4,4,4,
        5,5,5,5,0
    };

    const std::vector<uint16_t> distance_base = {
        1,2,3,4,5,7,9,13,17,25,
        33,49,65,97,129,193,257,385,513,769,
        1025,1537,2049,3073,4097,6145,8193,12289,16385,24577
    };
    const std::vector<uint8_t> distance_extra = {
        0,0,0,0,1,1,2,2,3,3,
        4,4,5,5,6,6,7,7,8,8,
        9,9,10,10,11,11,12,12,13,13
    };

    enum class ErrorCode : uint8_t
    {
        Okay, BitBroken, UnknownCompress, BadHuffmanDecode 
    };

    class BitReader
    {
    private:
        const uint8_t* data;
        size_t remain;
        uint32_t bit_buf;
        int bit_cnt;
    public:
        BitReader(const uint8_t* data, size_t len)
        {
            this->data = data;
            this->remain = len;
            this->bit_buf = 0;
            this->bit_cnt = 0;
        }

        int getCnt()
        {
            return bit_cnt;
        }

        size_t getRemain() 
        {
            return remain;;
        }

        std::optional<uint32_t> read_bit()
        {
            if (bit_cnt == 0) {
                if (remain == 0) {
                    return std::nullopt;
                }
                bit_buf = *data++;
                remain--;
                bit_cnt = 8;
            }
            uint32_t bit = bit_buf & 1;
            bit_buf >>= 1;
            bit_cnt--;
            return bit;
        }

        std::optional<uint32_t> read_bits(int n)
        {
            uint32_t res = 0;
            for (int i = 0; i < n; ++i) {
                auto tmp = read_bit();
                if (tmp.has_value()) {
                    res |= (tmp.value() << i);
                } else {
                    return std::nullopt;
                }
            }
            return res;
        }

        void align_byte()
        {
            bit_cnt = 0;
            bit_buf = 0;
        }

        bool eof() const
        {
            return remain == 0 && bit_cnt == 0;
        }

        size_t remain_bytes() const
        {
            return remain;
        }
    };

    struct DeflateWindow
    {
        static constexpr size_t WINDOW_SIZE = 32768;
        std::vector<uint8_t> buf{};
        size_t wp = 0;
        std::vector<uint8_t>* out;

        DeflateWindow(std::vector<uint8_t>* out)
        {
            this->out = out;
            buf.resize(WINDOW_SIZE);
        }

        void push(uint8_t b)
        {
            buf[wp] = b;
            wp = (wp + 1) & (WINDOW_SIZE - 1);
            if (out) {
                out->push_back(b);
            }
        }

        void copy(size_t dist, size_t len)
        {
            for (size_t i = 0; i < len; ++i) {
                size_t src_pos = (wp - dist + WINDOW_SIZE) & (WINDOW_SIZE - 1);
                uint8_t b = buf[src_pos];
                push(b);
            }
        }
    };

    static constexpr std::array<uint8_t, 286> fix_huffman_length =
    {
        // 0~143: 8bit, 144
        8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
        8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
        8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
        8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
        8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
        8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
        8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
        8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
        8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
        // 144~255:9bit,112
        9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
        9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
        9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
        9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
        9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
        9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
        9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
        //256~279:7bit,24
        7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
        7,7,7,7,7,7,7,7,
        //280~285:8bit,6
        8,8,8,8,8,8
    };

    static constexpr std::array<uint8_t,32> rev5_tab = {
    0x00,0x10,0x08,0x18,0x04,0x14,0x0c,0x1c,
    0x02,0x12,0x0a,0x1a,0x06,0x16,0x0e,0x1e,
    0x01,0x11,0x09,0x19,0x05,0x15,0x0d,0x1d,
    0x03,0x13,0x0b,0x1b,0x07,0x17,0x0f,0x1f
    };

    static constexpr std::array<uint32_t, 16> fix_huffman_length_count = 
    {
        0, 0, 0, 0, 0, 0, 0,
        24, 150, 112,
        0, 0 ,0, 0, 0 ,0 
    };

    template<size_t N>
    static inline std::optional<uint32_t> decodeLiteralLength(BitReader& bits, const std::array<uint8_t, N>& length, const std::array<uint32_t, 16>& counts)
    {
        std::array<uint32_t, 16> base, first_code;
        
        uint32_t code = 0;
        for(int l = 1; l <= 15; l++) {
            first_code[l] = code;
            base[l] = code;
            code = (code + counts[l]) << 1;
        }

        code = 0;
        for(int l = 1; l <= 15; l++) {
            auto _b = bits.read_bit();
            if (!_b.has_value()) return std::nullopt;
            uint32_t b = _b.value();
            code = (code << 1) | b;

            uint32_t start = first_code[l];
            uint32_t count = counts[l];
            if(code >= start && code < start + count)
            {
                uint32_t offset = code - start;
                for(uint32_t s = 0; s < length.size(); s++) {
                    if(length[s] == l) {
                        if(offset == 0) {
                            return s;
                        }
                        offset--;
                    }
                    
                }
                return std::nullopt;
            }
        }
        return std::nullopt;
    }

    static inline std::optional<uint32_t> decodeLiteralLength(BitReader& bits, const std::vector<uint8_t>& length, const std::array<uint32_t, 16>& counts)
    {
        std::array<uint32_t, 16> base, first_code;
        
        uint32_t code = 0;
        for(int l = 1; l <= 15; l++) {
            first_code[l] = code;
            base[l] = code;
            code = (code + counts[l]) << 1;
        }

        code = 0;
        for(int l = 1; l <= 15; l++) {
            auto b = bits.read_bit().value();
            code = (code << 1) | b;

            uint32_t start = first_code[l];
            uint32_t count = counts[l];
            if(code >= start && code < start + count)
            {
                uint32_t offset = code - start;
                for(uint32_t s = 0; s < length.size(); s++) {
                    if(length[s] == l) {
                        if(offset == 0) {
                            return s;
                        }
                        offset--;
                    }
                    
                }
                return std::nullopt;
            }
        }
        return std::nullopt;
    }

    static inline std::optional<uint32_t> getLengthFromSymbol(BitReader& br, uint32_t sym)
    {
        constexpr std::pair<uint16_t, uint8_t> length_table[] = {
            {3,0}, {4,0}, {5,0}, {6,0}, {7,0}, {8,0}, {9,0}, {10,0},
            {11,0}, {13,1}, {15,1}, {17,1},
            {19,2}, {23,2}, {27,2}, {31,2},
            {35,3}, {43,3}, {51,3}, {59,3},
            {67,4}, {83,4}, {99,4}, {115,4},
            {131,5}, {163,5}, {195,5}, {227,5},
            {258,0}
        };
        uint32_t idx = sym - 257;
        if (idx >= std::size(length_table))
            return std::nullopt;

        auto e = length_table[idx];
        uint32_t add = 0;
        if (e.second > 0)
        {
            auto v = br.read_bits(e.second);
            if (!v) return std::nullopt;
            add = *v;
        }
        return e.first+ add;
    }

    static inline std::optional<uint32_t> getDistanceFromSymbol(BitReader& br, uint32_t sym)
    {
        constexpr std::pair<uint16_t, uint8_t> dist_table[] = {
            {1,0}, {2,0}, {3,0}, {4,0},
            {5,1}, {7,1},
            {9,2}, {13,2},
            {17,3}, {25,3},
            {33,4}, {49,4},
            {65,5}, {97,5},
            {129,6}, {193,6},
            {257,7}, {385,7},
            {513,8}, {769,8},
            {1025,9}, {1537,9},
            {2049,10}, {3073,10},
            {4097,11}, {6145,11},
            {8193,12}, {12289,12},
            {16385,13}, {24577,13}
        };

        if (sym >= std::size(dist_table))
            return std::nullopt;
        auto e = dist_table[sym];
        uint32_t add = 0;
        if(e.second > 0)
        {
            auto v = br.read_bits(e.second);
            if(!v) return std::nullopt;
            add = *v;
        }
        return e.first + add;
    }

    static constexpr std::array<uint8_t,32> fixed_dist_lookup = {
        0, 1, 2, 3, 4, 5, 6, 7,
        8, 9,10,11,12,13,14,15,
        16,17,18,19,20,21,22,23,
        24,25,26,27,28,29,0xff,0xff
    };

    inline std::tuple<std::unique_ptr<std::vector<uint8_t>>, ErrorCode> load(std::vector<uint8_t>* data)
    {
        auto result = std::make_unique<std::vector<uint8_t>>();

        uint8_t* zlib_ptr = data->data();
        size_t total_remain = data->size();

        uint8_t zlib_cmf = BitStream::get8(zlib_ptr);
        total_remain -= 1;
        uint8_t zlib_flg = BitStream::get8(zlib_ptr);
        total_remain -= 1;

        BitReader zlib_bitstream(zlib_ptr, total_remain);
        DeflateWindow window(result.get());

        bool not_end_loop = true;
        while (not_end_loop) {
            /* the BFINAL: 1 mean the last block. */
            auto _BFINAL = zlib_bitstream.read_bit();
            uint32_t BFINAL;
            if (_BFINAL.has_value()) BFINAL = _BFINAL.value();
            else return std::make_tuple(std::move(result), ErrorCode::BitBroken);
            if (BFINAL == 1)  not_end_loop = false;
            /* the BTYPE  */
            auto _BTYPE = zlib_bitstream.read_bits(2);
            uint32_t BTYPE;
            if (_BTYPE.has_value()) BTYPE = _BTYPE.value();
            else return std::make_tuple(std::move(result), ErrorCode::BitBroken);

            switch (BTYPE) {
            /* Direct */
            case 0:
            {
                zlib_bitstream.align_byte();
                auto _len = zlib_bitstream.read_bits(16);
                uint16_t len;
                if (_len.has_value()) len = _len.value();
                else return std::make_tuple(std::move(result), ErrorCode::BitBroken);

                auto _nlen = zlib_bitstream.read_bits(16);
                uint16_t nlen;
                if (_nlen.has_value()) nlen = _nlen.value();
                else return std::make_tuple(std::move(result), ErrorCode::BitBroken);

                if ((len ^ nlen) != 0xFFFFU) {
                    return std::make_tuple(nullptr, ErrorCode::BitBroken);
                }

                for (uint16_t i = 0; i < len; ++i)
                {
                    uint8_t b = (uint8_t)(zlib_bitstream.read_bits(8).value());
                    window.push(b);
                }
            }
            break;
            /* fixed huffman */
            case 1:
            {
                while (true)
                {
                    auto symbol = decodeLiteralLength(zlib_bitstream, fix_huffman_length, fix_huffman_length_count);
                    if (!symbol.has_value()) break;
                    if (symbol == 256) break;
                    if (symbol < 256) {
                        window.push(symbol.value());
                    } else {        
                        auto length = getLengthFromSymbol(zlib_bitstream, symbol.value()).value();
                        auto distance_symbol = fixed_dist_lookup[rev5_tab[zlib_bitstream.read_bits(5).value()]];
                        auto distance = getDistanceFromSymbol(zlib_bitstream, distance_symbol).value();
                        window.copy(distance, length);
                    }
                }
                
            }
            break;
            /* dynamic huffman */
            case 2:
            {
                uint32_t hlit_raw  = zlib_bitstream.read_bits(5).value();
                uint32_t hdist_raw = zlib_bitstream.read_bits(5).value();
                uint32_t hclen_raw = zlib_bitstream.read_bits(4).value();

                uint32_t hlit  = hlit_raw + 257;
                uint32_t hdist = hdist_raw + 1;
                uint32_t hclen = hclen_raw + 4;

                constexpr std::array<uint8_t, 19> code_len_order = {
                    16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15
                };
                std::array<uint8_t, 19> code_length_lens =  {0};
                for(uint32_t i = 0; i < hclen; ++i)
                {
                    auto v = zlib_bitstream.read_bits(3);
                    code_length_lens[code_len_order[i]] = v.value();
                }

                std::array<uint32_t,16> cl_counts = {0};
                for(uint8_t len : code_length_lens)
                {
                    if(len != 0)
                        cl_counts[len]++;
                }

                std::vector<uint8_t> main_lens;
                main_lens.reserve(hlit + hdist);
                uint8_t last_len = 0;

                while(main_lens.size() < hlit + hdist)
                {
                    auto sym_opt = decodeLiteralLength(zlib_bitstream, code_length_lens, cl_counts);
                    if(!sym_opt)
                    {
                        return std::make_tuple(std::move(result), ErrorCode::BadHuffmanDecode);
                    }
                    uint32_t sym = sym_opt.value();

                    if(sym <= 15)
                    {
                        main_lens.push_back((uint8_t)sym);
                        last_len = (uint8_t)sym;
                    }
                    else if(sym == 16)
                    {
                        auto n = zlib_bitstream.read_bits(2).value();
                        uint32_t cnt = 3 + n;
                        for(uint32_t i = 0; i < cnt; i++)
                            main_lens.push_back(last_len);
                    }
                    else if(sym == 17)
                    {
                        auto n = zlib_bitstream.read_bits(3).value();
                        uint32_t cnt = 3 + n;
                        for(uint32_t i = 0; i < cnt; i++)
                            main_lens.push_back(0);
                    }
                    else if(sym == 18)
                    {
                        auto n = zlib_bitstream.read_bits(7).value();
                        uint32_t cnt = 11 + n;
                        for(uint32_t i = 0; i < cnt; i++)
                            main_lens.push_back(0);
                    }
                }

                std::vector<uint8_t> literal_length_length(main_lens.begin(), main_lens.begin() + hlit);
                std::vector<uint8_t> distance_length(main_lens.begin() + hlit, main_lens.end());


                std::array<uint32_t,16> literal_counts = {0};
                for(uint8_t len : literal_length_length)
                {
                    if(len != 0)
                        literal_counts[len]++;
                }

                std::array<uint32_t,16> dist_counts = {0};
                for(uint8_t len : distance_length)
                {
                    if(len != 0)
                        dist_counts[len]++;
                }

                while(true)
                {
                    auto sym_opt = decodeLiteralLength(zlib_bitstream, literal_length_length, literal_counts);
                    if(!sym_opt)
                    {
                        return std::make_tuple(std::move(result), ErrorCode::BadHuffmanDecode);
                    }
                    uint32_t symbol = sym_opt.value();

                    if(symbol == 256)
                        break;

                    if(symbol < 256)
                    {
                        window.push((uint8_t)symbol);
                    }
                    else
                    {
                        auto len_opt = getLengthFromSymbol(zlib_bitstream, symbol);
                        if(!len_opt)
                            return std::make_tuple(std::move(result), ErrorCode::BadHuffmanDecode);
                        uint32_t length = len_opt.value();

                        auto dist_sym_opt = decodeLiteralLength(zlib_bitstream, distance_length, dist_counts);
                        if(!dist_sym_opt)
                            return std::make_tuple(std::move(result), ErrorCode::BadHuffmanDecode);
                        uint32_t dist_sym = dist_sym_opt.value();

                        auto dist_val_opt = getDistanceFromSymbol(zlib_bitstream, dist_sym);
                        if(!dist_val_opt)
                            return std::make_tuple(std::move(result), ErrorCode::BadHuffmanDecode);
                        uint32_t dist = dist_val_opt.value();

                        window.copy(dist, length);
                    }
                }
            }
            break;
            default:
                return std::make_tuple(std::move(result), ErrorCode::BitBroken);
            }
        }
        return std::make_tuple(std::move(result), ErrorCode::Okay);;
    }
}