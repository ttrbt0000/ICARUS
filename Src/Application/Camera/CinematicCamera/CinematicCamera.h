#pragma once

#include "../CameraState.h"

class CinematicCamera
{
public:
    using Vector3 = DirectX::SimpleMath::Vector3;
    using Matrix = DirectX::SimpleMath::Matrix;

    enum class Mode
    {
        Orbit,
        Fixed,        // Rear-quarter tracking shot
        Side,
        FrontQuarter
    };

    void Init(float width, float height);
    void Update(float dt);
    void OnWindowSizeChanged(float width, float height);

    // Both modes use the same reference shot at zero heading (+Z).
    // orbitSeconds is the time needed to circle the aircraft once.
    void SetOrbitAndFixedShot(
        const Vector3& angledCameraPosition,
        const Vector3& lookTarget,
        float orbitSeconds
    );

    // Update the world-space target without resetting the orbit.
    // Call Update afterwards to rebuild the camera matrices.
    void SetTargetPosition(const Vector3& target);

    // Horizontal flight heading in radians; pitch and bank do not tilt the camera.
    void SetTargetHeading(float yawRadians);

    // Normalized actual turn strength: 0 = straight, 1 = maximum turn.
    void SetTurnAmount(float amount);

    // Title departure: stop orbiting, settle behind the aircraft if needed,
    // then brake camera translation to a world-space stop.
    void PrepareDeparture();
    bool IsDepartureReady() const;
    void BeginDeparture();

    void SetMode(Mode mode);
    Mode GetMode() const { return m_mode; }

    const CameraState& GetState() const { return m_state; }
    const Matrix& GetViewMatrix() const { return m_state.view; }
    const Matrix& GetProjMatrix() const { return m_state.projection; }
    const Vector3& GetPosition() const { return m_state.position; }

private:
    void UpdateShotOffset(float dt);
    void UpdateDeparture(float dt);
    void UpdateCameraPosition();
    void UpdateViewMatrix();

private:
    CameraState m_state{};

    Mode m_mode = Mode::Fixed;

    Vector3 m_fixedOffset = Vector3(10.0f, 4.0f, -12.0f);
    Vector3 m_lookTarget = Vector3(0.0f, 2.0f, 0.0f);

    // Inertia is applied to the relative shot angle, not to world position.
    float m_targetYaw = 0.0f;
    float m_followYaw = 0.0f;
    float m_verticalLag = 0.0f;

    static constexpr float HeadingResponse = 1.8f;
    static constexpr float MaxHeadingLagDegrees = 22.0f;
    static constexpr float VerticalResponse = 3.5f;
    static constexpr float MaxVerticalLag = 0.75f;

    // Local polar coordinates keep transitions outside the aircraft.
    float m_shotAngle = 0.0f;
    float m_shotRadius = 15.6205f;
    float m_shotHeight = 4.0f;

    static constexpr float ShotResponse = 2.2f;
    static constexpr float MaxShotDegreesPerSecond = 35.0f;
    static constexpr float SideRadius = 13.0f;
    static constexpr float SideHeight = 2.3f;
    static constexpr float FrontRadius = 14.0f;
    static constexpr float FrontHeight = 3.0f;
    static constexpr float FrontAngleDegrees = 48.0f;

    float m_orbitRadius = 15.6205f;
    float m_orbitHeight = 4.0f;
    float m_orbitStartAngle = 0.0f;
    float m_orbitAngle = 0.0f;
    float m_orbitSeconds = 20.0f;

    // Small, continuous orbit variations. No shot changes are required.
    static constexpr float OrbitRadiusVariation = 1.2f;
    static constexpr float OrbitHeightVariation = 0.8f;
    static constexpr float OrbitTurnSpeedScale = 0.65f;
    static constexpr float OrbitTurnResponse = 2.0f;
    float m_targetTurnAmount = 0.0f;
    float m_smoothedTurnAmount = 0.0f;
    static constexpr float DepartureBrakeSeconds = 0.35f;
    static constexpr float DepartureShotResponse = 4.0f;
    static constexpr float DepartureShotDegreesPerSecond = 110.0f;
    static constexpr float DepartureHeadingResponse = 4.5f;
    bool m_departurePreparing = false;
    bool m_departureActive = false;
    float m_departureElapsed = 0.0f;
    Vector3 m_departurePreviousTarget{};

    float m_aspectRatio = 16.0f / 9.0f;
};
