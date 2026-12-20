
#pragma once

#include "../CameraState.h"

class CockpitCamera
{
public:
    using Vector3 =
        DirectX::SimpleMath::Vector3;

    using Quaternion =
        DirectX::SimpleMath::Quaternion;

    using Matrix =
        DirectX::SimpleMath::Matrix;

    // =========================
    // Settings
    // =========================

    struct Settings
    {
        // 機体のローカル座標上のカメラ位置
        Vector3 localOffset = {
            0.0f,
            -0.1f,
            1.3f
        };

        float fovDegrees = 30.0f;
    };

    // =========================
    // Initialize / Update
    // =========================

    void Init(float width, float height);

    void Update(
        const Vector3& aircraftPosition,
        const Quaternion& aircraftRotation
    );

    void OnWindowSizeChanged(
        float width,
        float height
    );

    // =========================
    // Getters
    // =========================

    const CameraState& GetState() const
    {
        return m_state;
    }

    const Matrix& GetViewMatrix() const
    {
        return m_state.view;
    }

    const Matrix& GetProjMatrix() const
    {
        return m_state.projection;
    }

    const Vector3& GetPosition() const
    {
        return m_state.position;
    }

private:
    CameraState m_state{};
    Settings m_settings{};

    float m_aspectRatio = 16.0f / 9.0f;
};
