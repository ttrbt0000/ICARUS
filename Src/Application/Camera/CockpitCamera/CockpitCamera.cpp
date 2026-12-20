
#include "pch.h"
#include "CockpitCamera.h"

using namespace DirectX;
using namespace DirectX::SimpleMath;

// =========================
// Initialize
// =========================

void CockpitCamera::Init(
    float width,
    float height
)
{
    m_state.fovDegrees =
        m_settings.fovDegrees;

    OnWindowSizeChanged(width, height);
}

// =========================
// Projection
// =========================

void CockpitCamera::OnWindowSizeChanged(
    float width,
    float height
)
{
    if (width <= 0.0f || height <= 0.0f)
    {
        return;
    }

    m_aspectRatio = width / height;

    m_state.projection =
        XMMatrixPerspectiveFovLH(
            XMConvertToRadians(m_state.fovDegrees),
            m_aspectRatio,
            0.1f,
            5000.0f
        );
}

// =========================
// Update
// =========================

void CockpitCamera::Update(
    const Vector3& aircraftPosition,
    const Quaternion& aircraftRotation
)
{
    // =========================
    // Camera Position
    // =========================

    // ローカルオフセットを機体の向きに合わせて回転
    const Vector3 rotatedOffset =
        Vector3::Transform(
            m_settings.localOffset,
            aircraftRotation
        );

    m_state.position =
        aircraftPosition + rotatedOffset;

    // =========================
    // Camera Direction
    // =========================

    // このゲームではローカル+Zが機体前方
    Vector3 forward =
        Vector3::Transform(
            Vector3::Backward,
            aircraftRotation
        );

    Vector3 up =
        Vector3::Transform(
            Vector3::Up,
            aircraftRotation
        );

    forward.Normalize();
    up.Normalize();

    // =========================
    // Look Target
    // =========================

    m_state.lookTarget =
        m_state.position + forward * 100.0f;

    m_state.up = up;

    // =========================
    // View Matrix
    // =========================

    m_state.view = XMMatrixLookAtLH(
        m_state.position,
        m_state.lookTarget,
        m_state.up
    );
}
