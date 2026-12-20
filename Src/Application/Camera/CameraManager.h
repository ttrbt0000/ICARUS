
#pragma once

#include "ChaseCamera/ChaseCamera.h"
#include "CockpitCamera/CockpitCamera.h"

class CameraManager
{
public:
    using Vector3 =
        DirectX::SimpleMath::Vector3;

    using Quaternion =
        DirectX::SimpleMath::Quaternion;

    using Matrix =
        DirectX::SimpleMath::Matrix;

    // =========================
    // Camera Mode
    // =========================

    enum class Mode
    {
        Chase,
        Cockpit
    };

    // =========================
    // Initialize / Update
    // =========================

    void Init(float width, float height);

    void Update(
        float dt,
        const Vector3& targetPosition,
        const Quaternion& flightRotation,
        const Quaternion& aircraftRotation,
        float targetSpeed,
        float targetBankAngle
    );

    void OnWindowSizeChanged(
        float width,
        float height
    );

    void SnapBehind(
        const Vector3& targetPosition,
        const Quaternion& flightRotation
    );

    // =========================
    // Camera Mode
    // =========================

    void SetMode(Mode mode);

    void ToggleMode();

    Mode GetMode() const
    {
        return m_mode;
    }

    bool IsCockpitMode() const
    {
        return m_mode == Mode::Cockpit;
    }

    // =========================
    // Rear View
    // =========================

    void SetLookBack(bool lookBack);

    // =========================
    // Getters
    // =========================

    const Matrix& GetViewMatrix() const;

    const Matrix& GetProjMatrix() const;

    const Vector3& GetPosition() const;

    const Vector3& GetLookAtPosition() const;

private:
    Mode m_mode = Mode::Chase;

    ChaseCamera m_chaseCamera;
    CockpitCamera m_cockpitCamera;
};
