
#pragma once

#include <SimpleMath.h>
#include "AircraftCommand.h"

class Aircraft
{
public:
    Aircraft() = default;
    ~Aircraft() = default;

    void Update(
        float dt,
        const AircraftCommand& command
    );
    void Initialize(
        const DirectX::SimpleMath::Vector3& position,
        const DirectX::SimpleMath::Quaternion& rotation,
        float speed,
        int hp
    );

    void SetPosition(
        const DirectX::SimpleMath::Vector3& position
    )
    {
        m_position = position;
    }


    void SetRotation(
        const DirectX::SimpleMath::Quaternion& rotation
    )
    {
        m_rotation = rotation;
        m_rotation.Normalize();

        m_flightRotation = m_rotation;
    }


    // For a scripted presentation path, without running flight physics.
    void SetScriptedFlightState(
        const DirectX::SimpleMath::Vector3& position,
        const DirectX::SimpleMath::Quaternion& rotation,
        const DirectX::SimpleMath::Vector3& velocity,
        float bankAngle,
        float gLoad
    )
    {
        SetPosition(position);
        SetRotation(rotation);
        m_velocity = velocity;
        m_speed = velocity.Length();
        m_bankAngle = bankAngle;
        m_gLoad = gLoad;
    }


    // Position / Rotation
    DirectX::SimpleMath::Vector3 GetPosition() const
    {
        return m_position;
    }

    DirectX::SimpleMath::Quaternion GetRotation() const
    {
        return m_rotation;
    }

    // Flight
    DirectX::SimpleMath::Vector3 GetVelocity() const
    {
        return m_velocity;
    }

    float GetSpeed() const
    {
        return m_speed;
    }

    void ApplyDamage(int damage)
    {
        if (damage <= 0 || IsDestroyed())
        {
            return;
        }

        m_hp = (m_hp > damage)
            ? m_hp - damage
            : 0;
    }

    // HP
    int GetHP() const
    {
        return m_hp;
    }

    int GetMaxHP() const
    {
        return MaxHP;
    }

    bool IsDestroyed() const
    {
        return m_hp <= 0;
    }

    float GetBankAngle() const
    {
        return m_bankAngle;
    }

    const DirectX::SimpleMath::Quaternion& GetFlightRotation() const
    {
        return m_flightRotation;
    }

    float GetLowSpeedFactor() const
    {
        return m_lowSpeedFactor;
    }

    float GetGLoad() const
    {
        return m_gLoad;
    }

    DirectX::SimpleMath::Vector3 GetForward() const
    {
        return DirectX::SimpleMath::Vector3::Transform(
            DirectX::SimpleMath::Vector3::Backward,
            m_rotation
        );
    }

    DirectX::SimpleMath::Vector3 GetRight() const
    {
        return DirectX::SimpleMath::Vector3::Transform(
            DirectX::SimpleMath::Vector3::Right,
            m_rotation
        );
    }

    DirectX::SimpleMath::Vector3 GetUp() const
    {
        return DirectX::SimpleMath::Vector3::Transform(
            DirectX::SimpleMath::Vector3::Up,
            m_rotation
        );
    }

private:
    // Transform
    DirectX::SimpleMath::Vector3 m_position =
        DirectX::SimpleMath::Vector3::Zero;

    DirectX::SimpleMath::Quaternion m_rotation =
        DirectX::SimpleMath::Quaternion::Identity;

    DirectX::SimpleMath::Quaternion m_flightRotation = DirectX::SimpleMath::Quaternion::Identity;

    // Flight
    DirectX::SimpleMath::Vector3 m_velocity =
        DirectX::SimpleMath::Vector3::Zero;

    float m_speed = 0.0f;

    // Status
    static constexpr int MaxHP = 100;
    int m_hp = MaxHP;

    // 現在のバンク角（ラジアン）
    float m_bankAngle = 0.0f;

    float m_lowSpeedFactor = 0.0f;

    float m_gLoad = 1.0f;
};
