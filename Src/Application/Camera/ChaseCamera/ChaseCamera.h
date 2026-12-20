
#pragma once

#include "../CameraState.h"
#include "../../Config/FlightTuning.h"

class ChaseCamera
{
public:
    using Vector3 =
        DirectX::SimpleMath::Vector3;

    using Quaternion =
        DirectX::SimpleMath::Quaternion;

    using Matrix =
        DirectX::SimpleMath::Matrix;

    struct Settings
    {
        // Camera Position
        float distance = 4.5f;
        float height = 1.2f;

        // Look Ahead
        float lookAhead = 8.0f;
        float lookHeight = 0.7f;

        // Smoothing
        float positionLambda = 5.5f;
        float targetLambda = 16.0f;
        float rotationLambda = 8.0f;

        // Bank Follow (0.0 - 1.0)
        float rollFollowRatio = 0.3f;

        // FOV
        float fovMin = 30.0f;
        float fovMax = 36.0f;
        float fovLambda = 3.0f;

        // FOV Speed Range
        float minSpeed = FlightTuning::Aircraft::MinSpeed;
        float maxSpeed = FlightTuning::Aircraft::MaxSpeed;
    };

    void Init(float width, float height);

    void OnWindowSizeChanged(
        float width,
        float height
    );

    void Update(
        float dt,
        const Vector3& targetPosition,
        const Quaternion& targetRotation,
        float targetSpeed,
        float targetBankAngle
    );

    void SnapBehind(
        const Vector3& targetPosition,
        const Quaternion& targetRotation
    );


    // =========================
    // Rear View
    // =========================

    void SetLookBack(bool lookBack)
    {
        m_lookBack = lookBack;
    }

    bool IsLookingBack() const
    {
        return m_lookBack;
    }


    const CameraState& GetState() const
    {
        return m_state;
    }

    const Matrix& GetProjMatrix() const
    {
        return m_state.projection;
    }


    const Matrix& GetViewMatrix() const
    {
        return m_lookBack
            ? m_rearView
            : m_state.view;
    }

    const Vector3& GetPosition() const
    {
        return m_lookBack
            ? m_rearPosition
            : m_state.position;
    }

    const Vector3& GetLookAtPosition() const
    {
        return m_lookBack
            ? m_rearLookTarget
            : m_state.lookTarget;
    }


private:
    Quaternion CalculateCameraRotation(
        const Quaternion& flightRotation,
        float bankAngle
    ) const;

    void UpdateViewMatrix();
    void UpdateProjectionMatrix();

    void UpdateRearView(
        const Vector3& targetPosition
    );

    CameraState m_state{};
    Settings m_settings{};

    Quaternion m_cameraRotation =
        Quaternion::Identity;

    float m_aspectRatio = 16.0f / 9.0f;

    bool m_initialized = false;


    // =========================
    // Rear Camera State
    // =========================

    bool m_lookBack = false;

    Vector3 m_rearPosition =
        Vector3::Zero;

    Vector3 m_rearLookTarget =
        Vector3::Zero;

    Matrix m_rearView =
        Matrix::Identity;

};
