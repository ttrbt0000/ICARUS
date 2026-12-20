
#include "pch.h"
#include "ChaseCamera.h"

#include <algorithm>
#include <cmath>


using namespace DirectX;
using namespace DirectX::SimpleMath;

// =========================
// Initialize
// =========================

void ChaseCamera::Init(
    float width,
    float height
)
{
    m_initialized = false;
    m_cameraRotation = Quaternion::Identity;
    m_lookBack = false;

    m_state.fovDegrees = m_settings.fovMin;

    OnWindowSizeChanged(width, height);
}

// =========================
// Projection
// =========================

void ChaseCamera::OnWindowSizeChanged(
    float width,
    float height
)
{
    if (width <= 0.0f || height <= 0.0f)
    {
        return;
    }

    m_aspectRatio = width / height;

    UpdateProjectionMatrix();
}

void ChaseCamera::UpdateProjectionMatrix()
{
    m_state.projection =
        XMMatrixPerspectiveFovLH(
            XMConvertToRadians(m_state.fovDegrees),
            m_aspectRatio,
            0.1f,
            5000.0f
        );
}

// =========================
// Camera Rotation
// =========================

ChaseCamera::Quaternion
ChaseCamera::CalculateCameraRotation(
    const Quaternion& flightRotation,
    float bankAngle
) const
{
    // 機体のバンク角を一部だけ反映
    const float cameraBank =
        bankAngle * m_settings.rollFollowRatio;

    const Matrix bankMatrix =
        Matrix::CreateRotationZ(cameraBank);

    const Matrix flightMatrix =
        Matrix::CreateFromQuaternion(
            flightRotation
        );

    // Aircraftと同じ回転の適用順序
    const Matrix cameraMatrix =
        bankMatrix * flightMatrix;

    Quaternion rotation =
        Quaternion::CreateFromRotationMatrix(
            cameraMatrix
        );

    rotation.Normalize();

    return rotation;
}

// =========================
// Snap Behind
// =========================

void ChaseCamera::SnapBehind(
    const Vector3& targetPosition,
    const Quaternion& targetRotation
)
{
    m_cameraRotation =
        CalculateCameraRotation(
            targetRotation,
            0.0f
        );

    Vector3 forward = Vector3::Transform(
        Vector3::Backward,
        m_cameraRotation
    );

    Vector3 up = Vector3::Transform(
        Vector3::Up,
        m_cameraRotation
    );

    forward.Normalize();
    up.Normalize();

    m_state.position =
        targetPosition
        - forward * m_settings.distance
        + up * m_settings.height;

    m_state.lookTarget =
        targetPosition
        + forward * m_settings.lookAhead
        + up * m_settings.lookHeight;


    m_initialized = true;

    UpdateViewMatrix();
    UpdateRearView(targetPosition);
}

// =========================
// Update
// =========================

void ChaseCamera::Update(
    float dt,
    const Vector3& targetPosition,
    const Quaternion& targetRotation,
    float targetSpeed,
    float targetBankAngle
)
{
    if (dt <= 0.0f)
    {
        return;
    }

    if (!m_initialized)
    {
        SnapBehind(
            targetPosition,
            targetRotation
        );
    }

    // =========================
    // Desired Rotation
    // =========================

    const Quaternion desiredRotation =
        CalculateCameraRotation(
            targetRotation,
            targetBankAngle
        );

    // 回転を滑らかに補間
    const float rotationT =
        1.0f - std::exp(
            -m_settings.rotationLambda * dt
        );

    m_cameraRotation = Quaternion::Slerp(
        m_cameraRotation,
        desiredRotation,
        rotationT
    );

    m_cameraRotation.Normalize();

    // =========================
    // Camera Basis
    // =========================

    Vector3 forward = Vector3::Transform(
        Vector3::Backward,
        m_cameraRotation
    );

    Vector3 up = Vector3::Transform(
        Vector3::Up,
        m_cameraRotation
    );

    forward.Normalize();
    up.Normalize();

    // =========================
    // Desired Camera Position
    // =========================

    const Vector3 desiredPosition =
        targetPosition
        - forward * m_settings.distance
        + up * m_settings.height;

    // =========================
    // Desired Look Target
    // =========================

    const Vector3 desiredTarget =
        targetPosition
        + forward * m_settings.lookAhead
        + up * m_settings.lookHeight;


    // =========================
    // Position Smoothing
    // =========================

    const float positionT =
        1.0f - std::exp(
            -m_settings.positionLambda * dt
        );

    m_state.position = Vector3::Lerp(
        m_state.position,
        desiredPosition,
        positionT
    );

    // =========================
    // Camera Distance Limit
    // =========================

    // 追従遅れの上限が最大になる速度
    constexpr float distanceLimitSpeed =
        FlightTuning::Aircraft::MaxSpeed;

    // カメラの追従遅れを控えめに変化させる
    constexpr float minCameraLag = 7.0f;
    constexpr float maxCameraLag = 8.0f;

    const float distanceRatio = std::clamp(
        (targetSpeed - m_settings.minSpeed)
        / (distanceLimitSpeed - m_settings.minSpeed),
        0.0f,
        1.0f
    );

    const float allowedLag =
        minCameraLag
        + (maxCameraLag - minCameraLag)
        * distanceRatio;

    Vector3 cameraLag =
        m_state.position - desiredPosition;

    const float lagLength =
        cameraLag.Length();

    if (lagLength > allowedLag &&
        lagLength > 0.0001f)
    {
        m_state.position =
            desiredPosition
            + cameraLag * (allowedLag / lagLength);
    }

    // =========================
    // Target Smoothing
    // =========================

    const float targetT =
        1.0f - std::exp(
            -m_settings.targetLambda * dt
        );

    m_state.lookTarget = Vector3::Lerp(
        m_state.lookTarget,
        desiredTarget,
        targetT
    );

    // =========================
    // FOV
    // =========================

    const float speedRange = std::max(
        m_settings.maxSpeed - m_settings.minSpeed,
        0.001f
    );

    const float speedRatio = std::clamp(
        (targetSpeed - m_settings.minSpeed)
        / speedRange,
        0.0f,
        1.0f
    );

    const float desiredFov =
        m_settings.fovMin
        + (m_settings.fovMax - m_settings.fovMin)
        * speedRatio;

    const float fovT =
        1.0f - std::exp(
            -m_settings.fovLambda * dt
        );

    m_state.fovDegrees +=
        (desiredFov - m_state.fovDegrees)
        * fovT;


    UpdateProjectionMatrix();
    UpdateViewMatrix();

    // 後方確認カメラも毎フレーム更新する
    UpdateRearView(targetPosition);

}

// =========================
// View Matrix
// =========================

void ChaseCamera::UpdateViewMatrix()
{
    Vector3 viewForward =
        m_state.lookTarget - m_state.position;

    if (viewForward.LengthSquared() < 0.0001f)
    {
        return;
    }

    viewForward.Normalize();

    // 機体の基本姿勢に追従した上方向
    Vector3 cameraUp = Vector3::Transform(
        Vector3::Up,
        m_cameraRotation
    );

    // 視線と直交する右方向を計算
    Vector3 right =
        cameraUp.Cross(viewForward);

    if (right.LengthSquared() < 0.0001f)
    {
        right = Vector3::Transform(
            Vector3::Right,
            m_cameraRotation
        );

        right -=
            viewForward * right.Dot(viewForward);
    }

    if (right.LengthSquared() < 0.0001f)
    {
        const Vector3 fallback =
            std::abs(viewForward.Dot(Vector3::Right))
            < 0.9f
            ? Vector3::Right
            : Vector3::Forward;

        right =
            fallback
            - viewForward * fallback.Dot(viewForward);
    }

    right.Normalize();

    m_state.up =
        viewForward.Cross(right);

    m_state.up.Normalize();

    m_state.view = XMMatrixLookAtLH(
        m_state.position,
        m_state.lookTarget,
        m_state.up
    );
}


// =========================
// Rear View Camera
// =========================

void ChaseCamera::UpdateRearView(
    const Vector3& targetPosition
)
{
    // 機体の進行方向
    Vector3 forward = Vector3::Transform(
        Vector3::Backward,
        m_cameraRotation
    );

    // カメラの上方向
    Vector3 up = Vector3::Transform(
        Vector3::Up,
        m_cameraRotation
    );

    forward.Normalize();
    up.Normalize();

    // =========================
    // Rear Camera Position
    // =========================

    // 機体の前方にカメラを配置
    constexpr float rearDistance = 10.0f;
    constexpr float rearHeight = 1.5f;

    m_rearPosition =
        targetPosition
        + forward * rearDistance
        + up * rearHeight;

    // =========================
    // Rear Camera Target
    // =========================

    // 機体の後ろ側を見る
    m_rearLookTarget =
        targetPosition
        - forward * m_settings.lookAhead
        + up * m_settings.lookHeight;

    // =========================
    // Rear View Matrix
    // =========================

    m_rearView = XMMatrixLookAtLH(
        m_rearPosition,
        m_rearLookTarget,
        up
    );
}
