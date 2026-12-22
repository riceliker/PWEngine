#include "PWEngine/math.hpp"
#include "PWEngineBackend/window.hpp"
#include "PWEngineFile/image.hpp"
#include "PWEngineBackend/gpu.hpp"
#include "PWEngineFile/obj.hpp"
#include "PWEngineFrontend/Utils3D/camera.hpp"
#include "PWEngineBackend/shader.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <memory>
#include <string>
#include <vector>

static const std::string scene_vertex_shader_code = R"(
    #version 450

    layout(location = 0) in vec3 in_position;
    layout(location = 1) in vec3 in_normal;
    layout(location = 2) in vec2 in_uv;

    layout(location = 0) out vec3 frag_normal;
    layout(location = 1) out vec2 frag_uv;

    layout(set = 0, binding = 0) uniform Camera {
        mat4 view;
        mat4 proj;
    } camera;

    layout(std430, set = 1, binding = 1) readonly buffer Model {
        mat4 vp[];
    } model;

    void main() {
        gl_Position = camera.proj * camera.view * model.vp[gl_InstanceIndex] * vec4(in_position, 1.0);
        frag_normal = in_normal;
        frag_uv = in_uv;
    }   
)";

static const std::string scene_fragment_shader_code = R"(

    #version 450

    layout(location = 0) in vec3 frag_normal;
    layout(location = 1) in vec2 frag_uv;

    layout(location = 0) out vec4 out_color;

    layout(set = 1, binding = 0) uniform sampler2D texture_sampler;

    void main() {
        out_color = texture(texture_sampler, frag_uv);
    }
)";

struct Mesh3D
{
    PWEngine::GPU::GPUInstance* p_instance;

    std::unique_ptr<PWEngine::GPU::DescriptorLayout> layout;
    std::unique_ptr<PWEngine::GPU::DescriptorSet> binding;

    std::unique_ptr<PWEngine::GPU::GPULocalBuffer> vertex_buffer;
    std::unique_ptr<PWEngine::GPU::GPULocalBuffer> index_buffer;
    size_t vertex_count = 0;

    std::unique_ptr<PWEngine::GPU::GPUBindingBuffer> storage_model_buffer;

    std::unique_ptr<PWEngine::GPU::GPUImage> image;
    std::unique_ptr<PWEngine::GPU::GPUImageView> image_view;

    Mesh3D(PWEngine::GPU::GPUInstance* instance, std::string model_path, std::string texture_path)
    {
        this->p_instance = instance;
        std::vector<PWEngine::GPU::DescriptorInfo> layout_binding_info = {
            {0, 1, PWEngine::GPU::ShaderType::Fragment, PWEngine::GPU::BindingType::image_sampler},
            {1, 1, PWEngine::GPU::ShaderType::Vertex, PWEngine::GPU::BindingType::storage},
        };
        this->layout = std::make_unique<PWEngine::GPU::DescriptorLayout>(this->p_instance, layout_binding_info);

        auto [model, model_err] = PWEngine::OBJ::ObjFile(model_path);
        PWEngine::sendLog(this->p_instance->log, PWEngine::LogType::Debug, std::format("Open obj file: Path:{}, Result: {}", model_path, static_cast<uint8_t>(model_err)));
        this->vertex_buffer = std::make_unique<PWEngine::GPU::GPULocalBuffer>(p_instance, PWEngine::GPU::BufferUsage::vertex, sizeof(PWEngine::Format::Vertex3D) * model->vertices.size(), model->vertices.data());
        this->index_buffer = std::make_unique<PWEngine::GPU::GPULocalBuffer>(p_instance, PWEngine::GPU::BufferUsage::index,sizeof(uint32_t) * model->indices.size(), model->indices.data());
        this->vertex_count = model->vertices.size();

        std::string err_msg = "";
        auto image = PWEngine::Image::loadTGA(texture_path, err_msg);
        PWEngine::sendLog(this->p_instance->log, PWEngine::LogType::Debug, std::format("Open tga file: Path:{}, Result: {}", texture_path, err_msg));
        this->image = std::make_unique<PWEngine::GPU::GPUImage>(p_instance, image.get(), true, true);

        this->storage_model_buffer = std::make_unique<PWEngine::GPU::GPUBindingBuffer>(p_instance, PWEngine::GPU::BufferUsage::storage, sizeof(PWEngine::Mat4));
        this->image_view = std::make_unique<PWEngine::GPU::GPUImageView>(this->image.get());

        this->binding = this->layout->createBinding();
        this->binding->update(0, {this->image_view.get(), this->storage_model_buffer.get()});
    }

    void setData(std::vector<PWEngine::Mat4>* transform)
    {
        memcpy(this->storage_model_buffer->map_pointer, transform->data(), transform->size() * sizeof(PWEngine::Mat4));
    }
};

struct ScenePipeline
{
    PWEngine::GPU::GPUInstance* p_instance;

    std::unique_ptr<Mesh3D> ground;
    std::unique_ptr<Mesh3D> model_mesh;
    std::unique_ptr<PWEngine::Utils3D::Camera> camera;

    std::unique_ptr<PWEngine::GPU::RenderPipeline> pipeline;

    bool is_in_screen = false;
    PWEngine::Vec2 last_mouse = {0 , 0};
    PWEngine::Vec2 look_degree = {0, 0};

    ScenePipeline(PWEngine::GPU::GPUInstance* instance)
    {
        this->p_instance = instance;
        this->model_mesh = std::make_unique<Mesh3D>(instance, "./assets/shot_game/viking_room.obj", "./assets/shot_game/viking_room.tga");
        this->ground = std::make_unique<Mesh3D>(instance, "./assets/public/box.obj", "./assets/shot_game/ground.tga");
        this->camera = std::make_unique<PWEngine::Utils3D::Camera>(instance);

        PWEngine::GPU::RenderPipelineInfo pipeline_info = {
            PWEngine::Shader::compilerShader(scene_vertex_shader_code, PWEngine::Shader::ShaderType::Vertex, "main").value(),
            PWEngine::Shader::compilerShader(scene_fragment_shader_code, PWEngine::Shader::ShaderType::Fragment, "main").value(),
            {{0,sizeof(PWEngine::Format::Vertex3D)}},
            {
                {0, 0, offsetof(PWEngine::Format::Vertex3D, position), PWEngine::GPU::VertexInput::Type::f32, PWEngine::GPU::VertexInput::Length::vec3},
                {0, 1, offsetof(PWEngine::Format::Vertex3D, normal), PWEngine::GPU::VertexInput::Type::f32, PWEngine::GPU::VertexInput::Length::vec3},
                {0, 2, offsetof(PWEngine::Format::Vertex3D, uv), PWEngine::GPU::VertexInput::Type::f32, PWEngine::GPU::VertexInput::Length::vec2},
            },
            {
                this->camera->getLayout(),
                this->model_mesh->layout.get(),
            },
            {{0, sizeof(float), PWEngine::GPU::ShaderType::Fragment}},
            PWEngine::GPU::RenderPipelineInfo::VertexTopology::Triangle_List,
            PWEngine::GPU::RenderPipelineInfo::CullMode::Front,
            std::nullopt,
            true
        };
        this->pipeline = std::make_unique<PWEngine::GPU::RenderPipeline>(this->p_instance, pipeline_info);        
    } 

    void updateCamera(PWEngine::GPU::RenderResult* result, PWEngine::Window::Window* window)
    {       
        /* get window */
        if (window->current_input->is_window_hover && window->current_input->curr_key[static_cast<uint8_t>(PWEngine::Window::Key::M_Left)])
        {
            window->setMouseCursor(PWEngine::Window::MouseInputMode::disable);
            is_in_screen = true;
            last_mouse = window->current_input->mouse_position;
        }

        if (window->current_input->curr_key[static_cast<uint8_t>(PWEngine::Window::Key::K_Escape)])
        {
            window->setMouseCursor(PWEngine::Window::MouseInputMode::show);
            is_in_screen = false;
        }

        PWEngine::Vec2 current_mouse = last_mouse;

        PWEngine::Vec2 dm{0,0};
        if (is_in_screen)
        {
            current_mouse = window->current_input->mouse_position;
            dm = current_mouse - last_mouse;
            last_mouse = current_mouse;
        }

        look_degree = {
            std::clamp(look_degree.x - (float)(dm.y*0.1), -89.9999f , 89.9999f),
            look_degree.y - (float)(dm.x*0.1)
        };

        last_mouse = current_mouse;

        this->camera->look_vector = PWEngine::Vec3(
            cos(PWEngine::deg2rad(look_degree.y)),
            sin(PWEngine::deg2rad(look_degree.y)),
            sin(PWEngine::deg2rad(look_degree.x))
        );

        float speed = 0.04;
        PWEngine::Vec2 move_plane_vertex = {0, 0};
        bool is_plane_move = false;
        if (window->current_input->curr_key[static_cast<uint8_t>(PWEngine::Window::Key::K_W)]) {
            move_plane_vertex.x = 1;
            is_plane_move = true;
        }
        if (window->current_input->curr_key[static_cast<uint8_t>(PWEngine::Window::Key::K_S)]) {
            move_plane_vertex.x = -1;
            is_plane_move = true;
        }
        if (window->current_input->curr_key[static_cast<uint8_t>(PWEngine::Window::Key::K_A)]) {
            move_plane_vertex.y = -1;
            is_plane_move = true;
        }
        if (window->current_input->curr_key[static_cast<uint8_t>(PWEngine::Window::Key::K_D)]) {
            move_plane_vertex.y = 1;
            is_plane_move = true;
        }  
        if (is_plane_move) {
            this->  camera->movePlaneToLook(speed * PWEngine::normal(move_plane_vertex));
        }
        

        if (window->current_input->curr_key[static_cast<uint16_t>(PWEngine::Window::Key::K_Up)])
        
            this->camera->position.z += speed;
        
        if (window->current_input->curr_key[static_cast<uint16_t>(PWEngine::Window::Key::K_Down)])
            this->camera->position.z -= speed;
        
        this->camera->proj_mode = PWEngine::Utils3D::Perspective {
            60,
            0.01,
            100
        };
        this->camera->update(result);
    } 

};

