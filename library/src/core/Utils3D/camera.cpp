#include "PWEngineCore/backend/Utils3D/camera.hpp"
#include "PWEngine/math.hpp"
#include "PWEngineCore/backend/gpu.hpp"
#include <variant>

namespace PWEngine::Utils3D 
{
    Camera::Camera(GPU::GPUInstance* instance)
    {
        this->p_instance = instance;
        std::vector<PWEngine::GPU::DescriptorInfo> binding_info = {
            {0, 1, PWEngine::GPU::ShaderType::Vertex, PWEngine::GPU::BindingType::uniform},
        };
        this->layout = std::make_unique<PWEngine::GPU::DescriptorLayout>(this->p_instance, binding_info);

        this->camera_matrix_buffer = std::make_unique<PWEngine::GPU::GPUBindingBuffer>(p_instance, PWEngine::GPU::BufferUsage::uniform, sizeof(CameraData));
        this->binding = this->layout->createBinding();
        this->binding->update(0, {camera_matrix_buffer.get()});
    }

    GPU::DescriptorLayout* Camera::getLayout()
    {
        return this->layout.get();
    }

    GPU::DescriptorSet* Camera::getDescriptor()
    {
        return this->binding.get();
    }

    void Camera::update(GPU::RenderResult* result)
    {
        Mat4 camera_view = PWEngine::look(position, position + look_vector, PWEngine::Vec3(0.0f, 0.0f, 1.0f));
        Mat4 camera_proj = Mat4(1);
        std::visit([&](auto& _arg){
            if constexpr (std::is_same_v<std::decay_t<decltype(_arg)>, Orthogonality>) {
                Orthogonality arg = _arg;
                
            } else if constexpr (std::is_same_v<std::decay_t<decltype(_arg)>, Perspective>){
                Perspective arg = _arg;
                camera_proj = PWEngine::perspective(PWEngine::deg2rad(arg.fov_degree), result->image_size.x / (float) result->image_size.y, arg.near , arg.far);
            }
        }, this->proj_mode);

        this->data = {
            camera_view, camera_proj
        };
        this->data.proj.rc(1, 1) *= -1;

        memcpy(this->camera_matrix_buffer->map_pointer, &this->data, sizeof(CameraData));
    }


}