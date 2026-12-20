
#include "pch.h"
#include "SAMSite.h"

#include <vector>

using namespace DirectX::SimpleMath;

void SAMSite::Initialize(
    const Vector3& position
)
{
    m_position = position;
    m_hp = 100;

    // 武装状態を初期化
    m_weapons = WeaponSystem{};
}

void SAMSite::Update(
    float dt,
    const Vector3& targetPosition,
    ProjectileSystem& projectileSystem
)
{
    if (IsDestroyed() || dt <= 0.0f)
    {
        return;
    }

    // =========================
    // SAM Fire Context
    // =========================

    WeaponFireContext fireContext{};

    // 発射台の少し上から発射
    constexpr float launchHeight = 3.0f;

    fireContext.position =
        m_position + Vector3::Up * launchHeight;

    // プレイヤー方向
    Vector3 direction =
        targetPosition - fireContext.position;

    if (direction.LengthSquared() < 0.0001f)
    {
        return;
    }

    direction.Normalize();

    fireContext.direction = direction;

    // SAMは固定設備なので移動速度なし
    fireContext.platformVelocity =
        Vector3::Zero;

    fireContext.team = ProjectileTeam::Enemy;

    // =========================
    // Lock On Candidates
    // =========================

    std::vector<LockOnCandidate> candidates;

    LockOnCandidate candidate{};

    // プレイヤー機のID
    candidate.index = 0;
    candidate.position = targetPosition;

    candidates.push_back(candidate);

    // =========================
    // Lock On Update
    // =========================

    m_weapons.UpdateLockOn(
        dt,
        fireContext,
        candidates
    );

    // =========================
    // Missile Fire
    // =========================

    const bool fireMissile =
        m_weapons.IsLockOnComplete();

    // 発射確認用
    const std::size_t previousCount =
        projectileSystem.GetMissiles().size();

    m_weapons.UpdateMissile(
        dt,
        fireMissile,
        fireContext,
        projectileSystem
    );

    if (projectileSystem.GetMissiles().size() > previousCount)
    {
        OutputDebugStringA(
            "[SAM] Missile Fired!\n"
        );
    }
}


void SAMSite::ApplyDamage(int damage)
{
    if (damage <= 0 || IsDestroyed())
    {
        return;
    }

    m_hp = (m_hp > damage)
        ? m_hp - damage
        : 0;
}
