#include "PWEngine/backend/window.hpp"
#include "PWEngine/math.hpp"
#include "_window.hpp"
#include <cstdint>

namespace PWEngine::Window
{
    static inline int key2GLFW(Key k)
    {
        switch (k)
        {
        case Key::K_A: return GLFW_KEY_A;
        case Key::K_B: return GLFW_KEY_B;
        case Key::K_C: return GLFW_KEY_C;
        case Key::K_D: return GLFW_KEY_D;
        case Key::K_E: return GLFW_KEY_E;
        case Key::K_F: return GLFW_KEY_F;
        case Key::K_G: return GLFW_KEY_G;
        case Key::K_H: return GLFW_KEY_H;
        case Key::K_I: return GLFW_KEY_I;
        case Key::K_J: return GLFW_KEY_J;
        case Key::K_K: return GLFW_KEY_K;
        case Key::K_L: return GLFW_KEY_L;
        case Key::K_M: return GLFW_KEY_M;
        case Key::K_N: return GLFW_KEY_N;
        case Key::K_O: return GLFW_KEY_O;
        case Key::K_P: return GLFW_KEY_P;
        case Key::K_Q: return GLFW_KEY_Q;
        case Key::K_R: return GLFW_KEY_R;
        case Key::K_S: return GLFW_KEY_S;
        case Key::K_T: return GLFW_KEY_T;
        case Key::K_U: return GLFW_KEY_U;
        case Key::K_V: return GLFW_KEY_V;
        case Key::K_W: return GLFW_KEY_W;
        case Key::K_X: return GLFW_KEY_X;
        case Key::K_Y: return GLFW_KEY_Y;
        case Key::K_Z: return GLFW_KEY_Z;

        case Key::K_0: return GLFW_KEY_0;
        case Key::K_1: return GLFW_KEY_1;
        case Key::K_2: return GLFW_KEY_2;
        case Key::K_3: return GLFW_KEY_3;
        case Key::K_4: return GLFW_KEY_4;
        case Key::K_5: return GLFW_KEY_5;
        case Key::K_6: return GLFW_KEY_6;
        case Key::K_7: return GLFW_KEY_7;
        case Key::K_8: return GLFW_KEY_8;
        case Key::K_9: return GLFW_KEY_9;

        case Key::K_Tilde: return GLFW_KEY_GRAVE_ACCENT;
        case Key::K_Minus: return GLFW_KEY_MINUS;
        case Key::K_Equal: return GLFW_KEY_EQUAL;
        case Key::K_LBracket: return GLFW_KEY_LEFT_BRACKET;
        case Key::K_RBracket: return GLFW_KEY_RIGHT_BRACKET;
        case Key::K_Sprit: return GLFW_KEY_BACKSLASH;
        case Key::K_Semicolon: return GLFW_KEY_SEMICOLON;
        case Key::K_Quotation: return GLFW_KEY_APOSTROPHE;
        case Key::K_Comma: return GLFW_KEY_COMMA;
        case Key::K_Decimal: return GLFW_KEY_PERIOD;
        case Key::K_Divide: return GLFW_KEY_SLASH;

        case Key::K_Escape: return GLFW_KEY_ESCAPE;
        case Key::K_Backspace: return GLFW_KEY_BACKSPACE;
        case Key::K_Tab: return GLFW_KEY_TAB;
        case Key::K_Caplock: return GLFW_KEY_CAPS_LOCK;
        case Key::K_Enter: return GLFW_KEY_ENTER;

        case Key::K_F1: return GLFW_KEY_F1;
        case Key::K_F2: return GLFW_KEY_F2;
        case Key::K_F3: return GLFW_KEY_F3;
        case Key::K_F4: return GLFW_KEY_F4;
        case Key::K_F5: return GLFW_KEY_F5;
        case Key::K_F6: return GLFW_KEY_F6;
        case Key::K_F7: return GLFW_KEY_F7;
        case Key::K_F8: return GLFW_KEY_F8;
        case Key::K_F9: return GLFW_KEY_F9;
        case Key::K_F10: return GLFW_KEY_F10;
        case Key::K_F11: return GLFW_KEY_F11;
        case Key::K_F12: return GLFW_KEY_F12;

        case Key::K_LShift: return GLFW_KEY_LEFT_SHIFT;
        case Key::K_RShift: return GLFW_KEY_RIGHT_SHIFT;
        case Key::K_LCtrl: return GLFW_KEY_LEFT_CONTROL;
        case Key::K_RCtrl: return GLFW_KEY_RIGHT_CONTROL;
        case Key::K_LAlt: return GLFW_KEY_LEFT_ALT;
        case Key::K_RAlt: return GLFW_KEY_RIGHT_ALT;
        case Key::K_LSuper: return GLFW_KEY_LEFT_SUPER;
        case Key::K_RSuper: return GLFW_KEY_RIGHT_SUPER;

        case Key::K_Space: return GLFW_KEY_SPACE;
        case Key::K_Up: return GLFW_KEY_UP;
        case Key::K_Down: return GLFW_KEY_DOWN;
        case Key::K_Left: return GLFW_KEY_LEFT;
        case Key::K_Right: return GLFW_KEY_RIGHT;

        case Key::Kp_Insert: return GLFW_KEY_INSERT;
        case Key::Kp_Delete: return GLFW_KEY_DELETE;
        case Key::Kp_Home: return GLFW_KEY_HOME;
        case Key::Kp_End: return GLFW_KEY_END;
        case Key::Kp_PageUp: return GLFW_KEY_PAGE_UP;
        case Key::Kp_PageDown: return GLFW_KEY_PAGE_DOWN;
        case Key::Kp_PrintScreen: return GLFW_KEY_PRINT_SCREEN;
        case Key::Kp_ScrollLock: return GLFW_KEY_SCROLL_LOCK;
        case Key::Kp_PauseBreak: return GLFW_KEY_PAUSE;
        case Key::Kp_NumLock: return GLFW_KEY_NUM_LOCK;
        case Key::Kp_Divide: return GLFW_KEY_KP_DIVIDE;
        case Key::Kp_Multiply: return GLFW_KEY_KP_MULTIPLY;
        case Key::Kp_Minus: return GLFW_KEY_KP_SUBTRACT;
        case Key::Kp_Plus: return GLFW_KEY_KP_ADD;
        case Key::Kp_Enter: return GLFW_KEY_KP_ENTER;
        case Key::Kp_Decimal: return GLFW_KEY_KP_DECIMAL;
        case Key::Kp_0: return GLFW_KEY_KP_0;
        case Key::Kp_1: return GLFW_KEY_KP_1;
        case Key::Kp_2: return GLFW_KEY_KP_2;
        case Key::Kp_3: return GLFW_KEY_KP_3;
        case Key::Kp_4: return GLFW_KEY_KP_4;
        case Key::Kp_5: return GLFW_KEY_KP_5;
        case Key::Kp_6: return GLFW_KEY_KP_6;
        case Key::Kp_7: return GLFW_KEY_KP_7;
        case Key::Kp_8: return GLFW_KEY_KP_8;
        case Key::Kp_9: return GLFW_KEY_KP_9;

        case Key::G_A: return GLFW_GAMEPAD_BUTTON_A;
        case Key::G_B: return GLFW_GAMEPAD_BUTTON_B;
        case Key::G_X: return GLFW_GAMEPAD_BUTTON_X;
        case Key::G_Y: return GLFW_GAMEPAD_BUTTON_Y;
        case Key::G_Up: return GLFW_GAMEPAD_BUTTON_DPAD_UP;
        case Key::G_Down: return GLFW_GAMEPAD_BUTTON_DPAD_DOWN;
        case Key::G_Left: return GLFW_GAMEPAD_BUTTON_DPAD_LEFT;
        case Key::G_Right: return GLFW_GAMEPAD_BUTTON_DPAD_RIGHT;
        case Key::G_LBumper: return GLFW_GAMEPAD_BUTTON_LEFT_BUMPER;
        case Key::G_RBumper: return GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER;
        case Key::G_LThumb: return GLFW_GAMEPAD_BUTTON_LEFT_THUMB;
        case Key::G_RThumb: return GLFW_GAMEPAD_BUTTON_RIGHT_THUMB;
        case Key::G_Back: return GLFW_GAMEPAD_BUTTON_BACK;
        case Key::G_Start: return GLFW_GAMEPAD_BUTTON_START;
        case Key::G_Guide: return GLFW_GAMEPAD_BUTTON_GUIDE;

        case Key::M_Left: return GLFW_MOUSE_BUTTON_LEFT;
        case Key::M_Right: return GLFW_MOUSE_BUTTON_RIGHT;
        case Key::M_Middle: return GLFW_MOUSE_BUTTON_MIDDLE;
        default:
            return 0;
        }
    }

    void WindowManager::update()
    {
        glfwPollEvents();
        WindowProcess* focused_window = this->focused_window;
        if (focused_window != nullptr) {
            input_mutex.write([this, focused_window](){
                uint8_t index = static_cast<uint8_t>(Key::K_A);
                while (static_cast<Key>(index) != Key::EndOfKeyboard) {
                    this->input->curr_key[index] = glfwGetKey(focused_window->m_window->window, key2GLFW(static_cast<Key>(index)));
                    ++index;    
                }
                if (glfwJoystickIsGamepad(GLFW_JOYSTICK_1)) {
                    GLFWgamepadstate state;
                    glfwGetGamepadState(GLFW_JOYSTICK_1, &state);
                    index = static_cast<uint8_t>(Key::G_A);
                    while (static_cast<Key>(index) != Key::EndOfGamepad) {
                        this->input->curr_key[index] = state.buttons[key2GLFW(static_cast<Key>(index))];
                        ++index;
                    }
                    this->input->gamepad_left_thumb.x = state.axes[GLFW_GAMEPAD_AXIS_LEFT_X];
                    this->input->gamepad_left_thumb.y = state.axes[GLFW_GAMEPAD_AXIS_LEFT_Y];
                    this->input->gamepad_right_thumb.x = state.axes[GLFW_GAMEPAD_AXIS_RIGHT_X];
                    this->input->gamepad_right_thumb.y = state.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y];
                    this->input->gamepad_trigger.x = state.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER];
                    this->input->gamepad_trigger.y = state.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER];
                }
                index = static_cast<uint8_t>(Key::M_Left);
                while (static_cast<Key>(index) != Key::EndOfMouse) {
                    this->input->curr_key[index] = glfwGetMouseButton(focused_window->m_window->window, key2GLFW(static_cast<Key>(index)));
                    ++index;   
                }
                double x, y;
                glfwGetCursorPos(focused_window->m_window->window, &x, &y);
                this->input->mouse_position.x = x;
                this->input->mouse_position.y = y;

                this->input->is_window_should_close = glfwWindowShouldClose(focused_window->m_window->window);
                this->input->is_window_hover = glfwGetWindowAttrib(focused_window->m_window->window, GLFW_HOVERED);
            });
        }     
    }
}