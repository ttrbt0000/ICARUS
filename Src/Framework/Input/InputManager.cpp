#include "pch.h"
#include "InputManager.h"

using namespace DirectX;

void InputManager::Init(HWND hwnd)
{
    m_keyboard = std::make_unique<Keyboard>();
    m_mouse = std::make_unique<Mouse>();
    m_mouse->SetWindow(hwnd);
}

void InputManager::Update()
{
    // キーボードの更新
    auto kbState = m_keyboard->GetState();
    m_keyTracker.Update(kbState);

    // マウスの更新
    m_prevMouseState =
        m_mouseState;

    m_mouseState =
        m_mouse->GetState();

    // =========================
    // Mouse Delta
    // =========================

    m_mouseDelta =
        DirectX::SimpleMath::Vector2(
            static_cast<float>(
                m_mouseState.x
                ),
            static_cast<float>(
                m_mouseState.y
                )
        );

    if (m_ignoreNextMouseDelta)
    {
        m_mouseDelta =
            DirectX::SimpleMath::Vector2::Zero;

        m_ignoreNextMouseDelta = false;
    }

    // =========================
    // Left Click Trigger
    // =========================

    m_leftMouseTriggered =
        m_mouseState.leftButton
        &&
        !m_prevMouseState.leftButton;

    m_mouseTracker.Update(m_mouseState);

    /*if (m_mouseState.positionMode ==
        DirectX::Mouse::MODE_RELATIVE)
    {
        OutputDebugStringA(
            "Mouse State is Relative\n"
        );
    }
    else
    {
        OutputDebugStringA(
            "Mouse State is Absolute\n"
        );
    }*/
}

bool InputManager::IsKeyDown(Keyboard::Keys key) const
{
    return m_keyboard->GetState().IsKeyDown(key);
}

bool InputManager::IsKeyTriggered(Keyboard::Keys key) const
{
    return m_keyTracker.IsKeyPressed(key);
}

const Mouse::ButtonStateTracker& InputManager::GetMouseTracker() const
{
    return m_mouseTracker;
}

void InputManager::SetMouseModeRelative()
{
    if (!m_mouse)
    {
        return;
    }

    m_mouse->SetMode(
        DirectX::Mouse::MODE_RELATIVE
    );

    m_mouseDelta =
        DirectX::SimpleMath::Vector2::Zero;

    m_ignoreNextMouseDelta = true;
}

void InputManager::SetMouseModeAbsolute()
{
    if (!m_mouse)
    {
        return;
    }

    m_mouse->SetMode(
        DirectX::Mouse::MODE_ABSOLUTE
    );
}