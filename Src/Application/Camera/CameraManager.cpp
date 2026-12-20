
#include "pch.h"
#include "CameraManager.h"

// =========================
// Initialize
// =========================

void CameraManager::Init(
    float width,
    float height
)
{
    m_mode = Mode::Chase;

    m_chaseCamera.Init(width, height);
    m_cockpitCamera.Init(width, height);
}

// =========================
// Update
// =========================

void CameraManager::Update(
    float dt,
    const Vector3& targetPosition,
    const Quaternion& flightRotation,
    const Quaternion& aircraftRotation,
    float targetSpeed,
    float targetBankAngle
)
{
    // ChaseCameraは常に更新
    m_chaseCamera.Update(
        dt,
        targetPosition,
        flightRotation,
        targetSpeed,
        targetBankAngle
    );

    // CockpitCameraも常に更新
    m_cockpitCamera.Update(
        targetPosition,
        aircraftRotation
    );
}

// =========================
// Window Resize
// =========================

void CameraManager::OnWindowSizeChanged(
    float width,
    float height
)
{
    m_chaseCamera.OnWindowSizeChanged(
        width,
        height
    );

    m_cockpitCamera.OnWindowSizeChanged(
        width,
        height
    );
}

// =========================
// Snap Behind
// =========================

void CameraManager::SnapBehind(
    const Vector3& targetPosition,
    const Quaternion& flightRotation
)
{
    m_chaseCamera.SnapBehind(
        targetPosition,
        flightRotation
    );
}

// =========================
// Camera Mode
// =========================

void CameraManager::SetMode(Mode mode)
{
    m_mode = mode;
}

void CameraManager::ToggleMode()
{
    if (m_mode == Mode::Chase)
    {
        m_mode = Mode::Cockpit;
    }
    else
    {
        m_mode = Mode::Chase;
    }
}

// =========================
// Rear View
// =========================

void CameraManager::SetLookBack(bool lookBack)
{
    m_chaseCamera.SetLookBack(lookBack);
}

// =========================
// View Matrix
// =========================

const CameraManager::Matrix&
CameraManager::GetViewMatrix() const
{
    if (m_mode == Mode::Cockpit)
    {
        return m_cockpitCamera.GetViewMatrix();
    }

    return m_chaseCamera.GetViewMatrix();
}

// =========================
// Projection Matrix
// =========================

const CameraManager::Matrix&
CameraManager::GetProjMatrix() const
{
    if (m_mode == Mode::Cockpit)
    {
        return m_cockpitCamera.GetProjMatrix();
    }

    return m_chaseCamera.GetProjMatrix();
}

// =========================
// Camera Position
// =========================

const CameraManager::Vector3&
CameraManager::GetPosition() const
{
    if (m_mode == Mode::Cockpit)
    {
        return m_cockpitCamera.GetPosition();
    }

    return m_chaseCamera.GetPosition();
}

// =========================
// Look At Position
// =========================

const CameraManager::Vector3&
CameraManager::GetLookAtPosition() const
{
    if (m_mode == Mode::Cockpit)
    {
        return m_cockpitCamera.GetState().lookTarget;
    }

    return m_chaseCamera.GetLookAtPosition();
}
