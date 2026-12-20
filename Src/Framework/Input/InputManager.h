#pragma once
#include "pch.h"
#include <Keyboard.h>
#include <Mouse.h>

class InputManager
{
public:
    static InputManager& Instance()
    {
        static InputManager instance;
        return instance;
    }

    void Init(HWND hwnd);
    void Update();

    // キーが押されているか判定
    bool IsKeyDown(DirectX::Keyboard::Keys key) const;

    // キーが押された瞬間か判定（トリガー）
    bool IsKeyTriggered(DirectX::Keyboard::Keys key) const;

    // マウス
    DirectX::Mouse::State GetMouseState() const
    {
        return m_mouseState;
    }

    const DirectX::Mouse::ButtonStateTracker&
        GetMouseTracker() const;

    DirectX::SimpleMath::Vector2 GetMouseDelta() const
    {
        return m_mouseDelta;
    }

    bool IsLeftMouseTriggered() const
    {
        return m_leftMouseTriggered;
    }

    void SetMouseModeRelative();
    void SetMouseModeAbsolute();

private:
    InputManager() = default;
    ~InputManager() = default;

    std::unique_ptr<DirectX::Keyboard> m_keyboard;
    DirectX::Keyboard::KeyboardStateTracker m_keyTracker;

    std::unique_ptr<DirectX::Mouse> m_mouse;
    DirectX::Mouse::ButtonStateTracker m_mouseTracker;

    DirectX::Mouse::State
        m_mouseState{};

    DirectX::Mouse::State
        m_prevMouseState{};

    DirectX::SimpleMath::Vector2
        m_mouseDelta =
        DirectX::SimpleMath::Vector2::Zero;

    bool m_leftMouseTriggered = false;

    bool m_ignoreNextMouseDelta = false;
};