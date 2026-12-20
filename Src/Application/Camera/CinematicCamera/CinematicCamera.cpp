#include "pch.h"
#include "CinematicCamera.h"

#include <algorithm>
#include <cmath>

using namespace DirectX;
using namespace DirectX::SimpleMath;

void CinematicCamera::Init(float width, float height)
{
    m_state.fovDegrees = 40.0f;
    m_targetYaw = 0.0f;
    m_followYaw = 0.0f;
    m_verticalLag = 0.0f;
    m_targetTurnAmount = 0.0f;
    m_smoothedTurnAmount = 0.0f;

    OnWindowSizeChanged(width, height);

    // Initialize default orbit/fixed positions.
    SetOrbitAndFixedShot(
        m_lookTarget + m_fixedOffset,
        m_lookTarget,
        m_orbitSeconds
    );
}

void CinematicCamera::SetOrbitAndFixedShot(
    const Vector3& angledCameraPosition,
    const Vector3& lookTarget,
    float orbitSeconds
)
{
    m_departurePreparing = false;
    m_departureActive = false;
    m_departureElapsed = 0.0f;
    m_fixedOffset = angledCameraPosition - lookTarget;
    m_lookTarget = lookTarget;
    m_followYaw = m_targetYaw;
    m_verticalLag = 0.0f;
    m_orbitSeconds = std::max(orbitSeconds, 0.1f);

    const Vector3 offset = m_fixedOffset;
    m_orbitRadius = std::sqrt(offset.x * offset.x + offset.z * offset.z);
    m_orbitRadius = std::max(m_orbitRadius, 0.1f);
    m_orbitHeight = offset.y;

    // x = sin(angle) * radius; z = cos(angle) * radius.
    m_orbitStartAngle = std::atan2(offset.x, offset.z);
    m_orbitAngle = m_orbitStartAngle;
    m_shotAngle = m_orbitStartAngle;
    m_shotRadius = m_orbitRadius;
    m_shotHeight = m_orbitHeight;

    m_mode = Mode::Orbit;
    UpdateCameraPosition();
    UpdateViewMatrix();
}

void CinematicCamera::SetTargetPosition(const Vector3& target)
{
    // Keep a bounded vertical offset when the aircraft climbs or descends.
    // Do not lag the entire world position: the aircraft is moving too fast.
    m_verticalLag = std::clamp(
        m_verticalLag + m_lookTarget.y - target.y,
        -MaxVerticalLag,
        MaxVerticalLag);
    m_lookTarget = target;
}

void CinematicCamera::SetTargetHeading(float yawRadians)
{
    m_targetYaw = XMScalarModAngle(yawRadians);
}

void CinematicCamera::SetTurnAmount(float amount)
{
    m_targetTurnAmount = std::clamp(amount, 0.0f, 1.0f);
}

void CinematicCamera::PrepareDeparture()
{
    if (m_departureActive)
    {
        return;
    }
    m_departurePreparing = true;
    SetMode(Mode::Fixed);
}

bool CinematicCamera::IsDepartureReady() const
{
    // A front-facing camera must not be left in the aircraft's path.
    Vector3 offset = m_state.position - m_lookTarget;
    offset.y = 0.0f;
    if (offset.LengthSquared() < 0.01f)
    {
        return false;
    }
    offset.Normalize();
    const Vector3 forward(std::sin(m_targetYaw), 0.0f, std::cos(m_targetYaw));
    return offset.Dot(forward) <= -0.65f;
}

void CinematicCamera::BeginDeparture()
{
    if (m_departureActive)
    {
        return;
    }
    m_departurePreparing = false;
    m_departureActive = true;
    m_departureElapsed = 0.0f;
    m_departurePreviousTarget = m_lookTarget;
}

void CinematicCamera::UpdateDeparture(float dt)
{
    if (dt <= 0.0f)
    {
        return;
    }
    const Vector3 targetMovement = m_lookTarget - m_departurePreviousTarget;
    m_departurePreviousTarget = m_lookTarget;
    if (m_departureElapsed < DepartureBrakeSeconds)
    {
        // Integrate the remaining follow fraction (1 - smoothstep) over the
        // update interval. This gives a smooth stop at different frame rates.
        const float t0 = m_departureElapsed / DepartureBrakeSeconds;
        m_departureElapsed = std::min(m_departureElapsed + dt, DepartureBrakeSeconds);
        const float t1 = m_departureElapsed / DepartureBrakeSeconds;
        const auto integral = [](float t)
        {
            return t - t*t*t + 0.5f*t*t*t*t;
        };
        const float follow = DepartureBrakeSeconds * (integral(t1) - integral(t0)) / dt;
        m_state.position += targetMovement * std::clamp(follow, 0.0f, 1.0f);
    }

    // After braking, position remains fixed in world space. Keep aiming
    // at the aircraft throughout the departure, including the fade-out.
    m_state.lookTarget = m_lookTarget;
    UpdateViewMatrix();
}

void CinematicCamera::SetMode(Mode mode)
{
    if (m_mode == mode)
    {
        return;
    }

    m_mode = mode;

    if (m_mode == Mode::Orbit)
    {
        // Continue the orbit from the current shot, without jumping.
        m_orbitAngle = m_shotAngle;
    }

    // The displayed shot is interpolated in Update(), not teleported.
}

void CinematicCamera::Update(float dt)
{
    if (m_departureActive)
    {
        UpdateDeparture(dt);
        return;
    }

    if (dt > 0.0f)
    {
        // Follow the shortest angle across the -PI/+PI boundary.
        const float error = XMScalarModAngle(m_targetYaw - m_followYaw);
        const float headingResponse = m_departurePreparing
            ? DepartureHeadingResponse : HeadingResponse;
        const float blend = 1.0f - std::exp(-headingResponse * dt);
        m_followYaw = XMScalarModAngle(m_followYaw + error * blend);

        // Keep the aircraft-relative camera angle within a useful range.
        const float maxLag = XMConvertToRadians(MaxHeadingLagDegrees);
        const float lag = XMScalarModAngle(m_targetYaw - m_followYaw);
        m_followYaw = XMScalarModAngle(m_targetYaw -
            std::clamp(lag, -maxLag, maxLag));

        m_verticalLag *= std::exp(-VerticalResponse * dt);

        const float turnBlend = 1.0f - std::exp(-OrbitTurnResponse * dt);
        m_smoothedTurnAmount +=
            (m_targetTurnAmount - m_smoothedTurnAmount) * turnBlend;
    }

    if (m_mode == Mode::Orbit && dt > 0.0f)
    {
        const float speedScale = 1.0f -
            (1.0f - OrbitTurnSpeedScale) * m_smoothedTurnAmount;
        const float angularSpeed = (XM_2PI / m_orbitSeconds) * speedScale;
        m_orbitAngle += angularSpeed * dt;

        // Prevent an ever-growing angle during long title-screen sessions.
        if (m_orbitAngle >= XM_2PI || m_orbitAngle <= -XM_2PI)
        {
            m_orbitAngle = std::fmod(m_orbitAngle, XM_2PI);
        }
    }

    UpdateShotOffset(dt);
    UpdateCameraPosition();
    UpdateViewMatrix();
}

void CinematicCamera::UpdateShotOffset(float dt)
{
    if (dt <= 0.0f)
    {
        return;
    }

    float targetAngle = m_orbitStartAngle;
    float targetRadius = m_orbitRadius;
    float targetHeight = m_orbitHeight;

    switch (m_mode)
    {
    case Mode::Orbit:
    {
        targetAngle = m_orbitAngle;
        // Smooth periodic change; at the initial rear-quarter shot both
        // offsets are zero. Radius and height stay close to the base shot.
        const float phase = m_orbitAngle - m_orbitStartAngle;
        const float radiusWeight = 0.5f - 0.5f * std::cos(phase);
        const float heightWeight = 0.5f - 0.5f * std::cos(2.0f * phase);
        targetRadius += OrbitRadiusVariation * radiusWeight;
        targetHeight += OrbitHeightVariation * heightWeight;
        break;
    }
    case Mode::Side:
        targetAngle = XM_PIDIV2;
        targetRadius = SideRadius;
        targetHeight = SideHeight;
        break;
    case Mode::FrontQuarter:
        targetAngle = XMConvertToRadians(FrontAngleDegrees);
        targetRadius = FrontRadius;
        targetHeight = FrontHeight;
        break;
    case Mode::Fixed:
        break;
    }

    const float response = m_departurePreparing ? DepartureShotResponse : ShotResponse;
    const float angularLimit = m_departurePreparing
        ? DepartureShotDegreesPerSecond : MaxShotDegreesPerSecond;
    const float blend = 1.0f - std::exp(-response * dt);
    const float error = XMScalarModAngle(targetAngle - m_shotAngle);
    const float maxStep = XMConvertToRadians(angularLimit) * dt;
    m_shotAngle = XMScalarModAngle(m_shotAngle +
        std::clamp(error * blend, -maxStep, maxStep));
    m_shotRadius += (targetRadius - m_shotRadius) * blend;
    m_shotHeight += (targetHeight - m_shotHeight) * blend;
}

void CinematicCamera::UpdateCameraPosition()
{
    const Vector3 localOffset(
        std::sin(m_shotAngle) * m_shotRadius,
        m_shotHeight,
        std::cos(m_shotAngle) * m_shotRadius);

    // Rotate only by the smoothed horizontal heading. Keep the horizon level.
    const Vector3 worldOffset = Vector3::Transform(
        localOffset, Matrix::CreateRotationY(m_followYaw));

    m_state.position = m_lookTarget + worldOffset;
    m_state.position.y += m_verticalLag;
    m_state.lookTarget = m_lookTarget;
}

void CinematicCamera::OnWindowSizeChanged(float width, float height)
{
    if (width <= 0.0f || height <= 0.0f)
    {
        return;
    }

    m_aspectRatio = width / height;
    m_state.projection = XMMatrixPerspectiveFovLH(
        XMConvertToRadians(m_state.fovDegrees),
        m_aspectRatio,
        0.1f,
        5000.0f
    );
}

void CinematicCamera::UpdateViewMatrix()
{
    Vector3 forward = m_state.lookTarget - m_state.position;

    if (forward.LengthSquared() < 0.0001f)
    {
        return;
    }

    forward.Normalize();
    Vector3 up = Vector3::Up;

    if (std::abs(forward.Dot(up)) > 0.98f)
    {
        up = Vector3::Right;
    }

    m_state.up = up;
    m_state.view = XMMatrixLookAtLH(
        m_state.position,
        m_state.lookTarget,
        m_state.up
    );
}
