
#pragma once

#include <SimpleMath.h>
#include "../Projectile/ProjectileSystem.h"

// =========================
// Weapon Fire Context
// =========================

struct WeaponFireContext
{
    // 発射位置（ワールド座標）
    DirectX::SimpleMath::Vector3 position =
        DirectX::SimpleMath::Vector3::Zero;

    // 発射方向
    DirectX::SimpleMath::Vector3 direction =
        DirectX::SimpleMath::Vector3::Backward;

    // 発射元の速度
    DirectX::SimpleMath::Vector3 platformVelocity =
        DirectX::SimpleMath::Vector3::Zero;

    // 発射する弾のチーム
    ProjectileTeam team = ProjectileTeam::Player;
};

struct LockOnCandidate
{
    int index = -1;

    DirectX::SimpleMath::Vector3 position =
        DirectX::SimpleMath::Vector3::Zero;
};

class WeaponSystem
{
public:
    WeaponSystem() = default;
    ~WeaponSystem() = default;

    void UpdateGun(
        float dt,
        bool fireHeld,
        const WeaponFireContext& fireContext,
        ProjectileSystem& projectileSystem
    );

    void UpdateMissile(
        float dt,
        bool fireTriggered,
        const WeaponFireContext& fireContext,
        ProjectileSystem& projectileSystem
    );

    void UpdateLockOn(
        float dt,
        const WeaponFireContext& fireContext,
        const std::vector<LockOnCandidate>& candidates,
        float minAlignment = 0.95f
    );


    int GetLockOnTargetIndex() const
    {
        return m_lockTargetIndex;
    }

    bool IsLockOnComplete() const
    {
        return m_isLockComplete;
    }


private:
    float m_gunCooldown = 0.0f;
    float m_missileCooldown = 0.0f;

    // ロックオン対象
    int m_lockTargetIndex = -1;

    // ロックオン経過時間
    float m_lockTimer = 0.0f;

    // ロックオン完了状態
    bool m_isLockComplete = false;
};
