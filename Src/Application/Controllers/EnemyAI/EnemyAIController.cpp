
#include "pch.h"
#include "EnemyAIController.h"

#include "../../World/Aircraft/Aircraft.h"
#include "../../Config/FlightTuning.h"

#include <algorithm>
#include <cmath>
#include <string>

using namespace DirectX;
using namespace DirectX::SimpleMath;

void EnemyAIController::Initialize(
    const Aircraft& aircraft
)
{
    const Vector3 origin = aircraft.GetPosition();
    const Vector3 forward = aircraft.GetForward();
    const Vector3 right = aircraft.GetRight();

    constexpr float patrolForward = 300.0f;
    constexpr float patrolSide = 250.0f;

    // 4地点を順番に巡回する
    m_patrolPoints[0] =
        origin + forward * patrolForward;

    m_patrolPoints[1] =
        origin + forward * patrolForward
        + right * patrolSide;

    m_patrolPoints[2] =
        origin + right * patrolSide;

    m_patrolPoints[3] = origin;

    m_currentPoint = 0;
    m_state = State::Patrol;
    m_initialized = true;
}

AircraftCommand EnemyAIController::CreateCommand(
    const Aircraft& aircraft,
    const Aircraft& playerAircraft
)
{
    AircraftCommand command{};

    if (!m_initialized)
    {
        return command;
    }

    // =========================
    // Player Detection
    // =========================

    if (FlightTuning::EnemyAI::PatrolOnly)
    {
        // 飛行検証中は巡回状態を維持する
        m_state = State::Patrol;
    }
    else
    {
        const Vector3 toPlayer =
            playerAircraft.GetPosition()
            - aircraft.GetPosition();

        const float playerDistanceSq =
            toPlayer.LengthSquared();

        constexpr float detectionRange = 100.0f;
        constexpr float loseRange = 180.0f;

        // Patrol -> Chase
        if (m_state == State::Patrol &&
            playerDistanceSq <= detectionRange * detectionRange)
        {
            m_state = State::Chase;

            OutputDebugStringA(
                "[Enemy AI] Patrol -> Chase\n"
            );
        }
        // Chase -> Patrol
        else if (m_state == State::Chase &&
            playerDistanceSq >= loseRange * loseRange)
        {
            m_state = State::Patrol;

            OutputDebugStringA(
                "[Enemy AI] Chase -> Patrol\n"
            );
        }
    }

    // =========================
    // Target Selection
    // =========================

    Vector3 toTarget;

    switch (m_state)
    {
    case State::Patrol:
    {
        toTarget =
            m_patrolPoints[m_currentPoint]
            - aircraft.GetPosition();

        constexpr float reachRadius = 60.0f;

        if (toTarget.LengthSquared() <=
            reachRadius * reachRadius)
        {
            m_currentPoint =
                (m_currentPoint + 1)
                % m_patrolPoints.size();

            toTarget =
                m_patrolPoints[m_currentPoint]
                - aircraft.GetPosition();
        }

        break;
    }



    case State::Chase:
    {
        Vector3 chaseTarget =
            playerAircraft.GetPosition();

        // 最低安全高度（仮）
        constexpr float minSafeHeight = 35.0f;

        // 敵機の現在高度を基本的に維持する
        // ただし、低すぎる場合は上昇を目指す
        chaseTarget.y = std::max(
            aircraft.GetPosition().y,
            minSafeHeight
        );

        toTarget =
            chaseTarget - aircraft.GetPosition();

        break;
    }


    }

    if (toTarget.LengthSquared() < 0.0001f)
    {
        return command;
    }

    toTarget.Normalize();


    // =========================
    // Steering Control
    // =========================

    CalculateSteering(
        aircraft,
        toTarget,
        command
    );

    // =========================
    // Speed Control
    // =========================

    const float targetSpeed =
        FlightTuning::EnemyAI::PatrolSpeed;

    command.throttle = CalculateThrottle(
        aircraft.GetSpeed(),
        targetSpeed
    );

    // =========================
    // Gun Attack Decision
    // =========================

    command.fireGun = false;

    // Chase中のみ攻撃する
    if (m_state == State::Chase)
    {
        Vector3 playerDist =
            playerAircraft.GetPosition()
            - aircraft.GetPosition();

        const float distanceSq =
            playerDist.LengthSquared();

        constexpr float attackRange = 160.0f;
        constexpr float aimThreshold = 0.95f;

        if (distanceSq > 0.0001f &&
            distanceSq <= attackRange * attackRange)
        {
            playerDist.Normalize();

            // 機首方向とプレイヤー方向の一致度
            const float alignment =
                aircraft.GetForward().Dot(playerDist);
            // プレイヤーが機首の正面付近にいる場合
            if (alignment >= aimThreshold)
            {
                command.fireGun = true;
            }
        }
    }

    return command;

}

float EnemyAIController::CalculateThrottle(
    float currentSpeed,
    float targetSpeed
) const
{
    // 目標速度を機体性能の範囲内に制限
    targetSpeed = std::clamp(
        targetSpeed,
        FlightTuning::Aircraft::MinSpeed,
        FlightTuning::Aircraft::MaxSpeed
    );

    // 現在速度と目標速度の差
    const float speedError =
        targetSpeed - currentSpeed;

    // 速度差に応じた加減速入力
    const float throttle =
        speedError /
        FlightTuning::EnemyAI::SpeedResponseRange;

    return std::clamp(
        throttle,
        -1.0f,
        1.0f
    );
}

void EnemyAIController::CalculateSteering(
    const Aircraft& aircraft,
    const Vector3& targetDirection,
    AircraftCommand& command
) const
{
    // =========================
    // Aircraft Control Basis
    // =========================

    const Quaternion flightRotation =
        aircraft.GetFlightRotation();

    const Vector3 forward =
        aircraft.GetForward();

    const Vector3 right =
        Vector3::Transform(
            Vector3::Right,
            flightRotation
        );

    const Vector3 up =
        Vector3::Transform(
            Vector3::Up,
            flightRotation
        );

    // =========================
    // Target Direction
    // =========================

    const float localForward =
        targetDirection.Dot(forward);

    const float localRight =
        targetDirection.Dot(right);

    const float localUp =
        targetDirection.Dot(up);

    // 左右方向の角度差
    const float yawError =
        std::atan2(
            localRight,
            localForward
        );

    // 上下方向の角度差
    const float pitchError =
        std::atan2(
            localUp,
            std::sqrt(
                localForward * localForward
                + localRight * localRight
            )
        );

    // =========================
    // Steering
    // =========================

    command.steerX = std::clamp(
        yawError /
        XMConvertToRadians(
            FlightTuning::EnemyAI::YawResponseDegrees
        ),
        -1.0f,
        1.0f
    );

    command.steerY = std::clamp(
        pitchError /
        XMConvertToRadians(
            FlightTuning::EnemyAI::PitchResponseDegrees
        ),
        -1.0f,
        1.0f
    );
}