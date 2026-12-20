
#pragma once

#include <SimpleMath.h>
#include "../../Systems/Weapon/WeaponSystem.h"

class SAMSite
{
public:
    SAMSite() = default;
    ~SAMSite() = default;

    // 初期化
    void Initialize(
        const DirectX::SimpleMath::Vector3& position
    );

    void Update(
        float dt,
        const DirectX::SimpleMath::Vector3& targetPosition,
        ProjectileSystem& projectileSystem
    );


    // 設置位置
    const DirectX::SimpleMath::Vector3& GetPosition() const
    {
        return m_position;
    }

    // ダメージ
    void ApplyDamage(int damage);

    int GetHP() const
    {
        return m_hp;
    }

    bool IsDestroyed() const
    {
        return m_hp <= 0;
    }

    // 武装システム
    WeaponSystem& GetWeapons()
    {
        return m_weapons;
    }

private:
    // 設置位置
    DirectX::SimpleMath::Vector3 m_position =
        DirectX::SimpleMath::Vector3::Zero;

    // 耐久値
    int m_hp = 100;

    // SAM専用の武装
    WeaponSystem m_weapons;
};
