
#include "pch.h"
#include "PlayerController.h"
#include "../../../Framework/Input/InputManager.h"

#include <algorithm>

AircraftCommand PlayerController::CreateCommand(
    float steerX,
    float steerY,
    float throttle,
	bool fireGun,
	bool fireMissile
) const
{
    AircraftCommand command{};

    command.steerX =
        std::clamp(steerX, -1.0f, 1.0f);

    command.steerY =
        std::clamp(steerY, -1.0f, 1.0f);

    command.throttle =
        std::clamp(throttle, -1.0f, 1.0f);

    command.fireGun = fireGun;

	command.fireMissile = fireMissile;

    return command;
}



AircraftCommand PlayerController::CreateCommandFromInput(float dt)
{
    auto& input = InputManager::Instance();

    // =========================
    // Mouse
    // =========================


    float targetSteerX = 0.0f;
    float targetSteerY = 0.0f;

    auto mouseState = input.GetMouseState();

    if (mouseState.positionMode == DirectX::Mouse::MODE_RELATIVE)
    {
        auto delta = input.GetMouseDelta();

        constexpr float mouseSensitivity = 0.005f;

        // マウス移動量を仮想エイム位置に反映
        m_aimX = std::clamp(
            m_aimX + delta.x * mouseSensitivity,
            -1.0f,
            1.0f
        );

        m_aimY = std::clamp(
            m_aimY - delta.y * mouseSensitivity,
            -1.0f,
            1.0f
        );
    }


    constexpr float deadZone = 0.12f;

    // エイム位置
    DirectX::SimpleMath::Vector2 aim(m_aimX, m_aimY);

    // 画面中央からの距離
    float distance = aim.Length();

    targetSteerX = 0.0f;
    targetSteerY = 0.0f;

    if (distance > deadZone)
    {
        // デッドゾーン外側を0～1へ変換
        float amount = std::clamp(
            (distance - deadZone) / (1.0f - deadZone),
            0.0f,
            1.0f
        );

        // 斜め方向も含めて方向を維持
        DirectX::SimpleMath::Vector2 direction =
            aim / distance;

        targetSteerX = direction.x * amount;
        targetSteerY = direction.y * amount;
    }




    // =========================
    // Steering Smoothing
    // =========================

    constexpr float steerResponse = 12.0f;

    float t = std::clamp(
        steerResponse * dt,
        0.0f,
        1.0f
    );

    m_smoothedSteerX +=
        (targetSteerX - m_smoothedSteerX) * t;

    m_smoothedSteerY +=
        (targetSteerY - m_smoothedSteerY) * t;

    // =========================
    // Keyboard
    // =========================

    float throttle = 0.0f;

    if (input.IsKeyDown(DirectX::Keyboard::Keys::W))
    {
        throttle += 1.0f;
    }

    if (input.IsKeyDown(DirectX::Keyboard::Keys::S))
    {
        throttle -= 1.0f;
    }

    // =========================
    // Weapon Input
    // =========================

    bool fireGun =
        input.GetMouseState().leftButton;

    bool fireMissile =
		input.IsKeyTriggered(DirectX::Keyboard::Keys::Space);

    return CreateCommand(
        m_smoothedSteerX,
        m_smoothedSteerY,
        throttle,
        fireGun,
		fireMissile
    );

}

