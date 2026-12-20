
#include "pch.h"
#include "WeaponSystem.h"

#include <algorithm>
#include <cmath>

using namespace DirectX::SimpleMath;

void WeaponSystem::UpdateGun(
    float dt,
    bool fireHeld,
    const WeaponFireContext& fireContext,
    ProjectileSystem& projectileSystem
)
{
    if (dt <= 0.0f)
    {
        return;
    }

    // =========================
    // Gun Cooldown
    // =========================

    m_gunCooldown = std::max(
        0.0f,
        m_gunCooldown - dt
    );

    if (!fireHeld || m_gunCooldown > 0.0f)
    {
        return;
    }

    // =========================
    // Gun Parameters
    // =========================

    constexpr float fireInterval = 0.1f;
    constexpr float bulletSpeed = 250.0f;
    constexpr float bulletLifeTime = 2.0f;

    // =========================
    // Fire Direction
    // =========================

    Vector3 direction = fireContext.direction;

    if (direction.LengthSquared() < 0.0001f)
    {
        return;
    }

    direction.Normalize();

    // =========================
    // Bullet Spawn
    // =========================

    const Vector3 bulletVelocity =
        direction * bulletSpeed
        + fireContext.platformVelocity;

    projectileSystem.SpawnBullet(
        fireContext.position,
        bulletVelocity,
        bulletLifeTime,
        fireContext.team
    );

    m_gunCooldown = fireInterval;
}


void WeaponSystem::UpdateMissile(
    float dt,
    bool fireTriggered,
    const WeaponFireContext& fireContext,
    ProjectileSystem& projectileSystem
)
{
    if (dt <= 0.0f)
    {
        return;
    }

    // =========================
    // Missile Cooldown
    // =========================

    m_missileCooldown = std::max(
        0.0f,
        m_missileCooldown - dt
    );

    if (!fireTriggered || m_missileCooldown > 0.0f)
    {
        return;
    }

    // =========================
    // Missile Parameters
    // =========================

    constexpr float missileSpeed = 200.0f;
    constexpr float missileLifeTime = 6.0f;
    constexpr float fireInterval = 2.0f;

    // =========================
    // Launch Direction
    // =========================

    Vector3 direction = fireContext.direction;

    if (direction.LengthSquared() < 0.0001f)
    {
        return;
    }

    direction.Normalize();

    // 発射元の速度を引き継ぐ
    const Vector3 missileVelocity =
        direction * missileSpeed
        + fireContext.platformVelocity;

    // =========================
    // Spawn Missile
    // =========================

    // ロックオン完了時だけ追尾対象を設定
    const int targetId =
        m_isLockComplete
        ? m_lockTargetIndex
        : -1;

    projectileSystem.SpawnMissile(
        fireContext.position,
        missileVelocity,
        missileLifeTime,
        fireContext.team,
        targetId
    );

    m_missileCooldown = fireInterval;


    if (fireContext.team == ProjectileTeam::Player)
    {
        OutputDebugStringA(
            "[Weapon] Player Missile Fired!\n"
        );
    }
    else
    {
        OutputDebugStringA(
            "[Weapon] Enemy Missile Fired!\n"
        );
    }

}


void WeaponSystem::UpdateLockOn(
    float dt,
    const WeaponFireContext& fireContext,
    const std::vector<LockOnCandidate>& candidates,
    float minAlignment
)
{
    if (dt <= 0.0f)
    {
        return;
    }

    // =========================
    // Lock On Parameters
    // =========================

    constexpr float lockOnRange = 500.0f;
    constexpr float lockOnTime = 1.5f;

    // =========================
    // Find Target
    // =========================

    int bestTargetIndex = -1;
    float bestAlignment = minAlignment;

    Vector3 forward = fireContext.direction;

    if (forward.LengthSquared() > 0.0001f)
    {
        forward.Normalize();

        for (const auto& candidate : candidates)
        {
            if (candidate.index < 0)
            {
                continue;
            }

            Vector3 toTarget =
                candidate.position
                - fireContext.position;

            const float distanceSq =
                toTarget.LengthSquared();

            if (distanceSq < 0.0001f ||
                distanceSq > lockOnRange * lockOnRange)
            {
                continue;
            }

            toTarget.Normalize();

            const float alignment =
                forward.Dot(toTarget);

            // 機首の中心に近い対象を優先
            if (alignment > bestAlignment)
            {
                bestAlignment = alignment;
                bestTargetIndex = candidate.index;
            }
        }
    }

    // =========================
    // Target Changed
    // =========================

    if (bestTargetIndex != m_lockTargetIndex)
    {
        m_lockTargetIndex = bestTargetIndex;
        m_lockTimer = 0.0f;
        m_isLockComplete = false;
    }

    // 対象がいなければ終了
    if (m_lockTargetIndex < 0)
    {
        return;
    }

    // =========================
    // Lock On Progress
    // =========================

    if (!m_isLockComplete)
    {
        m_lockTimer += dt;

        if (m_lockTimer >= lockOnTime)
        {
            m_isLockComplete = true;

            OutputDebugStringA(
                "[Weapon] Lock On Complete!\n"
            );
        }
    }
}
