
#pragma once

#include "../../World/Aircraft/AircraftCommand.h"

#include <SimpleMath.h>
#include <array>
#include <cstddef>

class Aircraft;

class EnemyAIController
{
public:

    enum class State
    {
        Patrol,  // 巡回
        Chase,   // 追跡
        Attack,  // 攻撃（将来）
        Evade    // 回避（将来）
    };

    EnemyAIController() = default;
    ~EnemyAIController() = default;

    void Initialize(const Aircraft& aircraft);

    AircraftCommand CreateCommand(
        const Aircraft& aircraft,
        const Aircraft& playerAircraft
    );

    State GetState() const
    {
        return m_state;
    }

private:

    float CalculateThrottle(
        float currentSpeed,
        float targetSpeed
    ) const;

    void CalculateSteering(
        const Aircraft& aircraft,
        const DirectX::SimpleMath::Vector3& targetDirection,
        AircraftCommand& command
    ) const;
    
    std::array<DirectX::SimpleMath::Vector3, 4>
        m_patrolPoints{};

    std::size_t m_currentPoint = 0;

    bool m_initialized = false;


    // Enemy AI State
    State m_state = State::Patrol;

};
