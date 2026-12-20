
#include "pch.h"
#include "ProjectileSystem.h"

#include <algorithm>

using namespace DirectX::SimpleMath;

void ProjectileSystem::SpawnBullet(
    const Vector3& position,
    const Vector3& velocity,
    float lifeTime,
    ProjectileTeam team
)
{
    if (velocity.LengthSquared() < 0.0001f ||
        lifeTime <= 0.0f)
    {
        return;
    }

    Bullet bullet{};

    bullet.position = position;
    bullet.previousPosition = position;
    bullet.velocity = velocity;
    bullet.remainingLife = lifeTime;
    bullet.team = team;

    m_bullets.push_back(bullet);
}



void ProjectileSystem::SpawnMissile(
    const Vector3& position,
    const Vector3& velocity,
    float lifeTime,
    ProjectileTeam team,
    int targetId
)
{
    if (velocity.LengthSquared() < 0.0001f ||
        lifeTime <= 0.0f)
    {
        return;
    }

    Missile missile{};

    missile.position = position;
    missile.previousPosition = position;
    missile.velocity = velocity;
    missile.remainingLife = lifeTime;
    missile.team = team;

    // =========================
    // Homing Target
    // =========================

    missile.targetId = targetId;

    // 追尾対象は発射元と反対の陣営
    missile.targetTeam =
        team == ProjectileTeam::Player
        ? ProjectileTeam::Enemy
        : ProjectileTeam::Player;

    m_missiles.push_back(missile);
}



void ProjectileSystem::Update(
    float dt,
    const std::vector<MissileTarget>& targets) 
{
    if (dt <= 0.0f)
    {
        return;
    }

    // =========================
    // Bullet Movement
    // =========================

    for (auto& bullet : m_bullets)
    {
        bullet.previousPosition =
            bullet.position;

        bullet.position +=
            bullet.velocity * dt;

        bullet.remainingLife -= dt;
    }

    // =========================
    // Remove Expired Bullets
    // =========================

    m_bullets.erase(
        std::remove_if(
            m_bullets.begin(),
            m_bullets.end(),
            [](const Bullet& bullet)
            {
                return bullet.remainingLife <= 0.0f;
            }
        ),
        m_bullets.end()
    );



    // =========================
    // Missile Update
    // =========================

    constexpr float maxTurnRate =
        DirectX::XMConvertToRadians(120.0f);

    for (auto& missile : m_missiles)
    {
        missile.previousPosition = missile.position;

        // =========================
        // Homing
        // =========================

        if (missile.targetId >= 0)
        {
            const MissileTarget* target = nullptr;

            // 対象を検索
            for (const auto& candidate : targets)
            {
                if (candidate.id == missile.targetId &&
                    candidate.team == missile.targetTeam)
                {
                    target = &candidate;
                    break;
                }
            }

            if (target)
            {
                Vector3 desiredDirection =
                    target->position - missile.position;

                const float distanceSq =
                    desiredDirection.LengthSquared();

                if (distanceSq > 0.0001f)
                {
                    desiredDirection.Normalize();

                    const float speed =
                        missile.velocity.Length();

                    Vector3 currentDirection =
                        missile.velocity / speed;

                    // 現在の進行方向と目標方向の角度
                    const float dot =
                        std::clamp(
                            currentDirection.Dot(
                                desiredDirection
                            ),
                            -1.0f,
                            1.0f
                        );

                    const float angle = std::acos(dot);

                    if (angle > 0.0001f)
                    {
                        // 旋回軸
                        Vector3 axis =
                            currentDirection.Cross(
                                desiredDirection
                            );

                        // ほぼ真後ろの場合の対策
                        if (axis.LengthSquared() < 0.000001f)
                        {
                            axis = currentDirection.Cross(
                                Vector3::Up
                            );

                            if (axis.LengthSquared() < 0.000001f)
                            {
                                axis = currentDirection.Cross(
                                    Vector3::Right
                                );
                            }
                        }

                        axis.Normalize();

                        // 1フレームで回転できる最大角度
                        const float turnAngle =
                            std::min(
                                angle,
                                maxTurnRate * dt
                            );

                        const Quaternion rotation =
                            Quaternion::CreateFromAxisAngle(
                                axis,
                                turnAngle
                            );

                        Vector3 newDirection =
                            Vector3::Transform(
                                currentDirection,
                                rotation
                            );

                        newDirection.Normalize();

                        // 速度を維持して方向だけ変更
                        missile.velocity =
                            newDirection * speed;
                    }
                }
            }
            else
            {
                // 対象を失ったら直進に切り替え
                missile.targetId = -1;
            }
        }

        // =========================
        // Movement
        // =========================

        missile.position += missile.velocity * dt;

        missile.remainingLife -= dt;
    }

    // =========================
    // Remove Expired Missiles
    // =========================

    m_missiles.erase(
        std::remove_if(
            m_missiles.begin(),
            m_missiles.end(),
            [](const Missile& missile)
            {
                return missile.remainingLife <= 0.0f;
            }
        ),
        m_missiles.end()
    );


}


void ProjectileSystem::RemoveBullet(std::size_t index)
{
    if (index >= m_bullets.size())
    {
        return;
    }

    m_bullets.erase(
        m_bullets.begin() + index
    );
}

void ProjectileSystem::RemoveMissile(std::size_t index)
{
    if (index >= m_missiles.size())
    {
        return;
    }

    m_missiles.erase(
        m_missiles.begin() + index
    );
}
