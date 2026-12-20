#pragma once

#include <unordered_map>
#pragma once
#include "pwengine/math.hpp"
#include "PWEngineFile/image.hpp"
#include "PWEngineFile/json.hpp"

#include <cstdint>
#include <fstream>
#include <cstddef>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include <chrono>

namespace PWEngine::Model
{ 
    static inline uint8_t get8(uint8_t*& ptr)
    {
        return *ptr++;
    }

    static inline uint8_t get8m(uint8_t*& ptr)
    {
        return *ptr--;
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

    static inline bool isBlock(std::array<char, 4> text, uint32_t input)
    {
        uint32_t out = 0;
        out |= text[0] << (8 * 0);
        out |= text[1] << (8 * 1);
        out |= text[2] << (8 * 2);
        out |= text[3] << (8 * 3);

        return input == out;
    }

    enum class GlbErrorCode : uint8_t
    {
        Okay,
        CanNotOpenFile,
        NotGlbFile,
        VersionNotSupport,
        BrokenFile,
        JsonFileNotFound
    };

    using Index = std::size_t;
    constexpr Index invalid = static_cast<Index>(-1);

    struct Buffer
    {
        std::string uri;
        std::uint64_t uint8_t_length = 0;

        std::vector<std::uint8_t> external_data;
    };

    struct BufferView
    {
        Index buffer = invalid;
        std::uint64_t uint8_t_offset = 0;
        std::uint64_t uint8_t_length = 0;
        std::uint64_t uint8_t_stride = 0;
        std::int32_t target = 0;
    };

    struct Accessor
    {
        Index buffer_view = invalid;
        std::uint64_t uint8_t_offset = 0;
        std::uint32_t component_type = 0;
        std::uint64_t count = 0;
        std::string type;
        bool normalized = false;
    };

    struct Primitive
    {
        std::unordered_map<std::string, Index> attributes;

        Index indices = invalid;
        Index material = invalid;
        std::uint32_t mode = 4;

        std::vector<std::unordered_map<std::string, Index>> targets;
    };

    struct Mesh
    {
        std::string name;
        std::vector<Primitive> primitives;
        std::vector<float> weights;
    };

    struct Node
    {
        std::string name;
        std::vector<Index> children;

        std::optional<Vec3> translation;
        std::optional<Vec3> rotation;
        std::optional<Vec3> scale;
        std::optional<Mat4> matrix;

        Index mesh = invalid;
        Index skin = invalid;
        std::vector<float> weights;
    };

    struct Skin
    {
        std::string name;

        std::vector<Index> joints;

        Index inverse_bind_matrices = invalid;
        Index skeleton_root = invalid;
    };

    struct Texture
    {

    };

    struct Material 
    {
        uint64_t albedo_texture_id;
        uint64_t metal_rough_texture_id;
        uint64_t normal_texture_id;
        uint64_t occlusion_texture_id;
        uint64_t emissive_texture_id;

        Color base_color_factor;
        float metallic_factor;
        float roughness_factor;
        float normal_texture_scale;
        float occlusion_texture_strength;
        Vec3 emissive_factor;
        float alpha_cutoff;
        bool double_sided;
        JSON::JsonAST extras;
    };

    struct Sampler
    {
        std::optional<int> mag_filter;
        std::optional<int> min_filter;

        int wrap_s = 10497;
        int wrap_t = 10497;
    };

    struct Scene
    {
        std::string name;
        std::vector<Index> nodes;
    };

    struct AnimationSampler
    {
        Index input = invalid;   // accessor：时间戳（秒，SCALAR）
        Index output = invalid;  // accessor：关键帧值
        std::string interpolation = "LINEAR"; // LINEAR / STEP / CUBICSPLINE
    };

    struct AnimationChannelTarget
    {
        Index node = invalid;
        std::string path; // translation / rotation / scale / weights
    };

    struct AnimationChannel
    {
        Index sampler = invalid; // 指向同一个 Animation.samplers
        AnimationChannelTarget target;
    };

    struct Animation
    {
        std::string name;
        std::vector<AnimationSampler> samplers;
        std::vector<AnimationChannel> channels;
    };

    struct Asset
    {
        std::vector<Buffer> buffers;
        std::vector<BufferView> buffer_views;
        std::vector<Accessor> accessors;
        std::vector<Mesh> meshes;
        std::vector<Node> nodes;
        std::vector<Skin> skins;
        std::vector<Image::Image> images;
        std::vector<Texture> textures;
        std::vector<Material> materials;
        std::vector<Sampler> samplers;
        std::vector<Scene> scenes;
        std::vector<Animation> animations;

        Index default_scene = 0;

        std::vector<std::string> extensions_used;
        std::vector<std::string> extensions_required;
    };

    class GlbParser
    {
    private:
        JSON::JsonAST json;
        std::vector<uint8_t> bin;
    public:
        GlbParser();
        std::string loadFile(std::string path);
    };

    inline GlbParser::GlbParser()
    {

    }

    inline std::string GlbParser::loadFile(std::string path) 
    {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            return "Can not open the file: " + path + '.';
        }

        std::streamsize file_uint8_ts = file.tellg();

        file.seekg(0, std::ios::beg);
        std::vector<uint8_t> buffer(static_cast<size_t>(file_uint8_ts));

        if (!file.read(reinterpret_cast<char*>(buffer.data()), file_uint8_ts))
        {
            return "Can not open the file: " + path + ".";
        }
        
        uint8_t* ptr = buffer.data();
        uint32_t len = buffer.size();
        /* get header */
        if (len < 12) {
            return "The file: " + path + " is not a glb file.";
        } 
        if (!isBlock({'g', 'l', 'T', 'F'}, get32le(ptr))) {
            return "The file: " + path + " is not a glb file.";
        }
        uint32_t version = get32le(ptr);
        if (version != 2) {
            return "The file: " + path + "is not base of glTF 2.0 or later. No support.";
        }
        uint32_t total_length = get32le(ptr);
        if (total_length != len) {
            return "The file: " + path + " is broken.";
        }


        /* get Json */
        uint32_t json_length = get32le(ptr);
        if (json_length > total_length) {
            return "The file: " + path + " is broken.";
        }
        if (!isBlock({'J', 'S', 'O', 'N'}, get32le(ptr))) {
            return "The file: " + path + " is broken.";
        }

        std::vector<char> json_text;
        json_text.resize(json_length);
        memcpy(json_text.data(), ptr, json_length);
        std::string json_str(json_text.data(), json_text.size());
        this->json = JSON::JsonAST();
        this->json.load(json_str);

        total_length -= json_length;
        ptr += json_length;
        

        /* get bin */
        if (total_length != 0) {
            if (total_length < 12) {
                return "The file: " + path + " is broken. The header of bin block is too short.";
            }
            uint32_t bin_length = get32le(ptr);
            if (!isBlock({'B', 'I', 'N', 0}, get32le(ptr))) {
                return "The file: " + path + " is broken. The next header behind the Json block is must be a Bin block";
            }
            this->bin = std::vector<uint8_t>();
            this->bin.resize(bin_length);
            memcpy(this->bin.data(), ptr, bin_length); 
            
            /* check buffer */
            double json_bin_length = 0;
            {
                auto _json_buffers = this->json.getRoot()->getByKey("buffers");
                if (!_json_buffers.has_value()) {
                    return "The file: " + path + " is broken. Because the json path `/buffers` is not found.";
                }
                auto _json_buffers_0 = _json_buffers.value()->getByIndex(0);
                if (!_json_buffers_0.has_value()) {
                    return "The file: " + path + " is broken. Because the json path `/buffers/0` is not found.";
                }
                auto _json_buffers_0_uint8_tLength = _json_buffers_0.value()->getByKey("uint8_tLength");
                if (!_json_buffers_0_uint8_tLength.has_value()) {
                    return "The file: " + path + " is broken. Because the json path `/buffers/0/uint8_tLength` is not found.";
                }
                auto _json_bin_length = _json_buffers_0_uint8_tLength.value()->getValue();
                if (!_json_bin_length.has_value() || !_json_bin_length.value()->as<double>().has_value()) {
                    return "The file: " + path + " is broken. Because the json node `/buffers/0/uint8_tLength` is not value.";
                }
                json_bin_length = _json_bin_length.value()->as<double>().value();
            }
            
        }
        return "";
    }











    // //////////////
    // /// format ///
    // //////////////
    // struct Vertex3D
    // {    
    //     Vec3 position;
    //     Vec3 normal;
    //     Vec2 uv;
    //     std::vector<Vec4> tangents;
    // };

    // enum class AlphaMode {
    //     OPAQUE, MASK, BLEND
    // };

    // struct Material 
    // {
    //     std::unique_ptr<Image::Image> albedo;
    //     std::unique_ptr<Image::Image> metal_rough;
    //     std::unique_ptr<Image::Image> normal;
    //     std::unique_ptr<Image::Image> occlusion;
    //     std::unique_ptr<Image::Image> emissive;

    //     Color base_color_factor;
    //     float metallic_factor;
    //     float roughness_factor;
    //     float normal_texture_scale;
    //     float occlusion_texture_strength;
    //     Vec3 emissive_factor;
    //     float alpha_cutoff;
    //     bool double_sided;
    //     JSON::JsonAST extras;
    // };

    // struct Mesh
    // {
    //     Material* material;
    //     /* Vertex */
    //     std::vector<Vertex3D> vertices;
    //     /* Indices */
    //     std::vector<uint32_t> indices;
    //     /* AABB */
    //     Vec3 bounds_min;
    //     Vec3 bounds_max;
    // };

    // struct Skin
    // {
    //     Material* material;
    //     /* Vertex */
    //     std::vector<Vertex3D> vertices;
    //     /* Indices */
    //     std::vector<uint32_t> indices;
    //     /* Skin */
    //     std::vector<uint64_t> joints;
    //     std::vector<Vec4>     weights0;
    //     std::vector<Vec4>     weights1;
    //     /* AABB */
    //     Vec3 bounds_min;
    //     Vec3 bounds_max;
    // };

    // struct ModelNode
    // {
    //     ModelNode* parent;
    //     std::vector<ModelNode*> children;

    //     Vec3    translation;
    //     Vec3    scale;
    //     Vec3    rotation;
    //     bool    has_matrix;
    //     Mat4    matrix;

    //     Mesh* mesh;
    //     Skin* skin;
    // };

    // struct Model3D
    // {
    //     std::vector<Mesh> primitives;
    //     std::vector<Skin> skins;
    //     std::vector<Material> material;
    //     std::vector<ModelNode> node;
    // };

    // ////////////
    // /// tool ///
    // ////////////
    // static inline std::vector<std::string> spiltBy(std::string_view str, char sym)
    // {
    //     std::vector<std::string> out;
    //     std::string token = "";
    //     for (const auto& word: str)
    //     {
    //         if (word == sym)
    //         {
    //             if (token.size() == 0) continue;
    //             out.push_back(token);
    //             token = "";
    //         }
    //         else
    //             token += word; 
    //     }
    //     out.push_back(token);
    //     return out;
    // }

    // ////////////////
    // /// obj file ///
    // ////////////////

    // enum class ObjErrorCode 
    // {
    //     Okay = 0,
    //     CanNotOpenFile = 1,
    // };

    // inline std::tuple<std::unique_ptr<Model3D>, ObjErrorCode> loadObjFile(std::string path)
    // {
    //     auto result = std::make_unique<std::vector<Model3D>>();

    //     std::fstream file(path);
    //     if (!file.is_open())
    //         return std::make_tuple(std::move(result), ObjErrorCode::CanNotOpenFile);
    
    //     std::string text_line;
        
    //     std::vector<Format::Vertex3D> vertices;
    //     std::vector<uint32_t> indics;

    //     std::vector<Vec3> v;
    //     std::vector<Vec2> vt;
    //     std::vector<Vec3> vn;
    //     std::vector<std::vector<Size3<uint32_t>>> f;

    //     bool is_first_obj = true;
    //     while(std::getline(file, text_line))
    //     {
    //         auto line = spiltBy(text_line, ' ');
    //         if (line[0] == "")
    //         {
    //             continue;
    //         }
    //         else if (line[0] == "o")
    //         {
    //             if (is_first_obj) {
    //                 is_first_obj = false;
    //                 continue;
    //             }
    //             for (size_t i = 0; i < f.size(); ++i)
    //             {
    //                 for (const auto& index : f[i])
    //                 {
    //                     auto right_uv = vt[index.y-1];
    //                     right_uv.y = 1 - right_uv.y;
    //                     vertices.emplace_back(Format::Vertex3D{v[index.x-1], vn[index.z-1], right_uv});
    //                 }
    //             }
    //             for (size_t i = 0; i <= f.size()*3; ++i)
    //             {
    //                 indics.push_back(i);
    //             }

    //             result->emplace_back(std::move(vertices), std::move(indics));
    //             vertices = std::vector<Format::Vertex3D>();
    //             indics = std::vector<uint32_t>();
    //         }
    //         else if (line[0] == "v")
    //         {
    //             v.emplace_back(Vec3(std::stof(line[1]), std::stof(line[2]), std::stof(line[3])));
    //         }
    //         else if (line[0] == "vt")
    //         {
    //             vt.emplace_back(Vec2(std::stof(line[1]), std::stof(line[2])));
    //         }
    //         else if (line[0] == "vn")
    //         {
    //             vn.emplace_back(Vec3(std::stof(line[1]), std::stof(line[2]), std::stof(line[3])));
    //         }
    //         else if (line[0] == "f")
    //         {
    //             std::vector<Size3<uint32_t>> face;
    //             for (int i = 1; i < line.size(); ++i)
    //             {
    //                 auto face_index = spiltBy(line[i], '/');
    //                 face.emplace_back(Size3<uint32_t>(std::stoi(face_index[0]), std::stoi(face_index[1]), std::stoi(face_index[2])));
    //             }
    //             f.push_back(std::move(face));
    //         }
    //         else 
    //         {
    //             continue;
    //         } 
    //     }
    //     for (size_t i = 0; i < f.size(); ++i)
    //     {
    //         for (const auto& index : f[i])
    //         {
    //             auto right_uv = vt[index.y-1];
    //             right_uv.y = 1 - right_uv.y;
    //             vertices.emplace_back(Format::Vertex3D{v[index.x-1], vn[index.z-1], right_uv});
    //         }
    //     }
    //     for (size_t i = 0; i <= f.size()*3; ++i)
    //     {
    //         indics.push_back(i);
    //     }

    //     result->emplace_back(std::move(vertices), std::move(indics));
    //     vertices = std::vector<Format::Vertex3D>();
    //     indics = std::vector<uint32_t>();

    //     return std::make_tuple(std::move(result), ObjErrorCode::Okay);
    // }
}