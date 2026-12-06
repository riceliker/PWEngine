#include "PWEngine/backend/window.hpp"
#include "_window.hpp"
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace PWEngine::Window
{
    static void focus_callback(GLFWwindow* window, int focused)
    {
        WindowProcess* win_ptr = (WindowProcess*)glfwGetWindowUserPointer(window);
        glfwSetInputMode(win_ptr->m_window->window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        if (focused) {
            win_ptr->p_manager->focused_window = win_ptr;
            win_ptr->get_input = win_ptr->p_manager->input.get();
        } else if (win_ptr->p_manager->focused_window == win_ptr) {
            win_ptr->p_manager->focused_window = nullptr;
            win_ptr->get_input = nullptr;
        }
    }

    WindowProcess::WindowProcess(WindowManager* manager) : m_window(std::make_unique<Window>())
    {
        this->p_manager = manager;
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, true);
        auto window = glfwCreateWindow(1280, 720, "PWEngine", nullptr, nullptr);
        glfwSetWindowUserPointer(window, this);
        glfwSetWindowFocusCallback(window, focus_callback);

        this->m_window->window = window;
    }

    void WindowProcess::updateInput()
    {
        if (this->get_input == nullptr) {
            if (this->currect_input != nullptr) free(this->currect_input);
            this->currect_input = nullptr;
        } else{
            this->p_manager->input_mutex.read([&](){
                if (this->currect_input != nullptr) free(this->currect_input);
                this->currect_input = new Input(*this->get_input);
            });
        }
    }

    void WindowProcess::setWindowResolution(Vec2<uint32_t> resolution)
    {
        glfwSetWindowSize(this->m_window->window, resolution.x, resolution.y);
    }

    void WindowProcess::setWindowTitle(std::string name)
    {
        glfwSetWindowTitle(this->m_window->window, name.c_str());
    }

    void WindowProcess::setWindowPosition(Vec2<uint32_t> position)
    {
        glfwSetWindowPos(this->m_window->window, position.x, position.y);
    }

    void WindowProcess::setWindowIcon(Format::Image* image)
    {
        GLFWimage glfw_image{};
        glfw_image.width = image->size.x;
        glfw_image.height = image->size.y;
        glfw_image.pixels = image->data.data();
        glfwSetWindowIcon(this->m_window->window, 1, &glfw_image);
    }

    void WindowProcess::setMouseCursor(MouseInputMode mode)
    {
        switch (mode) 
        {
        case MouseInputMode::show:
            glfwSetInputMode(this->m_window->window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        break;
        case MouseInputMode::hide:
            glfwSetInputMode(this->m_window->window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
        break;
        case MouseInputMode::disable:
            glfwSetInputMode(this->m_window->window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        break;
        }
    }

    WindowProcess::~WindowProcess()
    {
        if (this->m_window->cursor != nullptr) glfwDestroyCursor(this->m_window->cursor);
        if (this->m_window->window != nullptr) glfwDestroyWindow(this->m_window->window);
        if (this->currect_input != nullptr) delete(this->currect_input);
    }
}
