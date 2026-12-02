#include "pwengine/app.hpp"
#include <memory>
#include <optional>

namespace PWEngine::App 
{
    Scene::Scene(AppTask* task)
    {
        this->p_task = task;
        this->gui_layer = std::make_unique<GUILayer>(this->p_task->p_instance);
    }
}