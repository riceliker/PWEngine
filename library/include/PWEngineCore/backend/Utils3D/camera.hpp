#pragma once

#include "PWEngine/math.hpp"
#include "PWEngineCore/backend/gpu.hpp"
#include <variant>
namespace PWEngine::Utils3D 
{
    struct CameraData
    {
        PWEngine::Mat4 view;
        PWEngine::Mat4 proj;
    };

    struct Orthogonality
    {

    };

    struct Perspective
    {
        float fov_degree;
        float near;
        float far;
    };

    class Camera
    {
    private:
        PWEngine::GPU::GPUInstance* p_instance;
        std::unique_ptr<PWEngine::GPU::DescriptorLayout> layout;
        std::unique_ptr<PWEngine::GPU::GPUBindingBuffer> camera_matrix_buffer;
        std::unique_ptr<PWEngine::GPU::DescriptorSet> binding;

        CameraData data = {Mat4(1), Mat4(1)};
    public:
        Camera(PWEngine::GPU::GPUInstance* instance);
        GPU::DescriptorLayout* getLayout();
        GPU::DescriptorSet* getDescriptor();

        PWEngine::Vec3 position = {0, 0, 0};
        PWEngine::Vec3 look_vector = {1, 0,0};
        std::variant<Orthogonality, Perspective> proj_mode;
        
        void update(GPU::RenderResult* result);
        void movePlaneToLook(PWEngine::Vec2 plane_step)
        {
            position.x += plane_step.x * look_vector.x;
            position.y += plane_step.x * look_vector.y;

            position.x += plane_step.y * look_vector.y;
            position.y -= plane_step.y * look_vector.x;
        }
        void moveVerticalToPitch(float step)
        {
            position.z += step * look_vector.z;
        }
    };
}