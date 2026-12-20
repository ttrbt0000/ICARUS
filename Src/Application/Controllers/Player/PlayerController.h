
#pragma once

#include "../../World/Aircraft/AircraftCommand.h"

class PlayerController
{
public:
    PlayerController() = default;
    ~PlayerController() = default;

    AircraftCommand CreateCommand(
        float steerX,
        float steerY,
        float throttle,
        bool fireGun,
		bool fireMissile
    ) const;

    // InputManagerから操作指示を生成
    AircraftCommand CreateCommandFromInput(float dt);

    DirectX::SimpleMath::Vector2 GetAimOffset() const
    {
        return { m_aimX, m_aimY };
    }

private:
    // マウスによる操舵位置
    float m_aimX = 0.0f;
    float m_aimY = 0.0f;
    float m_smoothedSteerX = 0.0f;
    float m_smoothedSteerY = 0.0f;
};
