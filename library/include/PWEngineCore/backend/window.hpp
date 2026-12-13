// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 riceliker and all contributors
#pragma once

#include "PWEngine/format.hpp"
#include "PWEngine/log.hpp"
#include "PWEngine/math.hpp"
#include "PWEngine/thread.hpp"

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>


namespace PWEngine::Window
{
    /* input */
    enum class Key : uint8_t
    {
        Unknown = 0,

        /* keyboard 1~64(127) */
        K_A=1, K_B, K_C, K_D, K_E, K_F, K_G, K_H, K_I, K_J, K_K, K_L, K_M,
        K_N, K_O, K_P, K_Q, K_R, K_S, K_T, K_U, K_V, K_W, K_X, K_Y, K_Z,
        K_0, K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9,
        K_Tilde, K_Minus, K_Equal, K_LBracket, K_RBracket, K_Sprit, 
        /* `~       -_       +=        [{           ]}       \|  */ 
        K_Semicolon, K_Quotation, K_Comma, K_Decimal, K_Divide, 
        /*   ;:           '"        ,<         .>        /?  */
        K_Escape, K_Backspace, K_Tab, K_Caplock, K_Enter,
        K_F1, K_F2, K_F3, K_F4, K_F5, K_F6, K_F7, K_F8, K_F9, K_F10, K_F11, K_F12,
        K_LShift, K_RShift, K_LCtrl, K_RCtrl, K_LAlt, K_RAlt, K_LSuper, K_RSuper,  
        K_Space, K_Up, K_Down, K_Left, K_Right, 

        Kp_Insert, Kp_Delete, Kp_Home, Kp_End, Kp_PageUp, Kp_PageDown,
        Kp_PrintScreen, Kp_ScrollLock, Kp_PauseBreak,
        Kp_NumLock, Kp_Divide, Kp_Multiply, Kp_Minus, Kp_Plus, Kp_Enter, Kp_Decimal,
        Kp_0, Kp_1, Kp_2, Kp_3, Kp_4, Kp_5, Kp_6, Kp_7, Kp_8, Kp_9,
        
        EndOfKeyboard,
        
        /* gamepad 128~160(32) */
        G_A=128, G_B, G_X, G_Y, G_Up, G_Down, G_Left, G_Right,
        G_LBumper, G_RBumper, G_LThumb, G_RThumb,
        G_Back, G_Start, G_Guide, 

        EndOfGamepad,

        /* mouse 161~177(16) */
        M_Left=161, M_Right, M_Middle,

        EndOfMouse,
        
        /* reserve 178-254(62) */
        EndOfEnum = 255
    };

    enum class MouseInputMode : uint8_t { show, hide, disable };

    class WindowManager;
    class WindowProcess;

    struct Input
    {
        Vec2<float> mouse_position;
        Vec2<float> mouse_scroll;
        Vec2<float> gamepad_left_thumb;
        Vec2<float> gamepad_right_thumb;
        Vec2<float> gamepad_trigger;
        std::array<bool, 256> prev_key;
        std::array<bool, 256> curr_key;
        bool is_window_should_close = false;
        bool is_window_hover = false;
          
        bool isKeyInput();
        bool isKeyPressed();
        bool isKeyRelease();
        Vec2<float> getMousePosition();
        Vec2<float> getMouseScroll();
        Vec2<float> getGamepadLeftThumb();
        Vec2<float> getGamepadRightThumb();
        Vec2<float> getGamepadTrigger();
        bool isWindowShouldClose();
        bool isWindowHover();
        friend class WindowManager;
    };

    class WindowProcess
    {
    private:
        
    public:
        struct Window;
        std::unique_ptr<Window> m_window;
        WindowManager* p_manager;
        
        Input* get_input = nullptr;
        Input* currect_input = (Input*)malloc(sizeof(Input));
        
        WindowProcess(WindowManager* manager);
        virtual ~WindowProcess();
        virtual bool process(double delta) = 0;
        void setWindowResolution(Vec2<uint32_t> resolution);
        void setWindowTitle(std::string name);
        void setWindowPosition(Vec2<uint32_t> position);
        void setWindowIcon(Format::Image* image);
        void setCursorIcon(Format::Image* image);
        void setMouseCursor(MouseInputMode mode);
        void updateInput();
    };

    class WindowManager
    {  
    private:
        std::unordered_map<std::string, std::unique_ptr<WindowProcess>> windows_map;
        MutexReadWrite queue_mutex;
        
        std::atomic<bool> is_stop = false;
        std::atomic<uint32_t> live_window = 0;
    public:
        LogSystem* p_log;
        std::atomic<WindowProcess*> focused_window{};
        MutexReadWrite input_mutex;
        std::unique_ptr<Input> input;
        WindowManager(LogSystem* log);
        ~WindowManager();
        void createWindowProcess(std::string name,  std::unique_ptr<WindowProcess> task);
        void launchWindowProcess(std::string name);
        void update();
        bool isExit();
        void exit();
    };
    
}