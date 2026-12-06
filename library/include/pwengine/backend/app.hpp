// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 riceliker and all contributors

// #pragma once

// #include "PWEngine/format.hpp"
// #include "PWEngine/backend/gpu.hpp"
// #include "PWEngine/backend/audio.hpp"
// #include "PWEngine/math.hpp"
// #include <cstddef>
// #include <cstdint>
// #include <memory>
// #include <string>
// #include <unordered_map>
// #include <vector>

// namespace PWEngine::App 
// {
//     class AppTask;
//     class Scene;

//     class GUILayer;
//     class GUIObject;
//     class GUITexture;

//     class CanvasLayer;

//     class AppTask : public GPU::Window
//     {
//     private:
//         std::unordered_map<std::string, std::unique_ptr<Scene>> scene_map;
//         std::unique_ptr<Audio::AudioContext> audio_context;
//         std::string next_scene = "main";
//         Scene* currect_scene;
//     public:
//         GPU::GPUInstance* p_instance;
//         AppTask(PWEngine::GPU::GPUInstance* gpu_instance, PWEngine::GPU::WindowInfo window_info, PWEngine::Audio::AudioInstance* audio_instance);
//         BitFlags<GPU::TaskProcessResultMask> process(double delta) override;
//         void addScene(std::string name, std::unique_ptr<Scene> scene);
//         void runScene();
//         friend class Scene;
//     };

//     class Scene
//     {
//     protected:
//         std::string scene_name;
//         std::unique_ptr<GUILayer> gui_layer;
//         std::unique_ptr<CanvasLayer> canvas_layer;
//     public:
//         AppTask* p_task;
//         Scene(AppTask* task);
//         virtual void ready() = 0;
//         virtual std::string process(double delta) = 0;
//         virtual void destroy() = 0;
//         virtual ~Scene() = default;
//         friend class AppTask;
//     };  

// /* GUI */
//     struct GUIVertex
//     {
//         PWEngine::Vec2<float> position;
//         PWEngine::Vec2<float> uv;
//     };

//     class GUITexture
//     {
//     private:
//         std::unique_ptr<GPU::GPUImage> image;
//         std::unique_ptr<GPU::GPUImageView> view;
//     public:
//         GUILayer* p_layer;
//         GUITexture(GUILayer* layer);
//         void setImage(Format::Image* image);
//         void setColor(Vec4<uint8_t> color);
//         friend class GUIObject;
//     };

//     class GUIObject
//     {
//     private:
//         std::unique_ptr<GPU::Binding> binding;
//         std::unique_ptr<GPU::GPUBindingBuffer> buffer;
//         GUITexture* texture;
//         Vec2<float> position = {0, 0};
//         Vec2<float> size = {1, 1};
//     public:
//         GUILayer* p_layer;
//         bool is_visible = true;
//         uint16_t z_index = 0;
//         GUIObject(GUILayer* p_layer);
//         void setTexture(GUITexture* texture);
//         void setTransform(Vec2<float> position, Vec2<float> size);
//         std::tuple<Vec2<float>, Vec2<float>> getTransform();
//         friend class GUILayer;
//     };

//     class ImdContainer
//     {
//     public:
//         ImdContainer(Vec2<float> position, Vec2<float> size);
//         void setTransform(Vec2<float> position, Vec2<float> size);
//         void pushCol();
//         void pushRow();
//         void pop();
//         void image();
//         void rect();
//         void text();
//     };

//     class GUILayer
//     {
//     private:
//         std::unique_ptr<GPU::RenderPipeline> pipeline;
//         std::unique_ptr<GPU::BindingLayout> layout;
//         void drawAll(GPU::WindowRecordCommand* cmd, GPU::ResultImage* result);
//     public:
//         GPU::GPUInstance* p_instance;
//         std::unique_ptr<DupDictionary<GUIObject>> gui_dict;
//         std::unique_ptr<DupDictionary<GUITexture>> texture_dict;

//         GUILayer(GPU::GPUInstance* p_instance);
//         std::unique_ptr<std::vector<GUIObject*>> findObjectByZIndex(uint16_t start, uint16_t end);
//         std::unique_ptr<std::vector<GUIObject*>> findObjectInArea(Vec2<uint32_t> start, Vec2<uint32_t> end);
//         std::unique_ptr<std::vector<GUIObject*>> findObjectInPosition(Vec2<uint32_t> position);
//         friend class AppTask;
//         friend class GUIObject;
//     };
// /* canvas */
//     class CanvasLayer
//     {

//     };
// }