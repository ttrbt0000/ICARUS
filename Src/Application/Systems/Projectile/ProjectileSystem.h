
#pragma once

#include <SimpleMath.h>
#include <vector>

enum class ProjectileTeam
{
    Player,
    Enemy
};

class ProjectileSystem
{
public:
    struct Bullet
    {
        DirectX::SimpleMath::Vector3 position =
            DirectX::SimpleMath::Vector3::Zero;

        DirectX::SimpleMath::Vector3 previousPosition =
            DirectX::SimpleMath::Vector3::Zero;

        DirectX::SimpleMath::Vector3 velocity =
            DirectX::SimpleMath::Vector3::Zero;

        float remainingLife = 0.0f;

        ProjectileTeam team = ProjectileTeam::Player;
    };

    struct Missile
    {
        DirectX::SimpleMath::Vector3 position =
            DirectX::SimpleMath::Vector3::Zero;

        DirectX::SimpleMath::Vector3 previousPosition =
            DirectX::SimpleMath::Vector3::Zero;

        DirectX::SimpleMath::Vector3 velocity =
            DirectX::SimpleMath::Vector3::Zero;

        float remainingLife = 0.0f;

        ProjectileTeam team = ProjectileTeam::Player;

        // í«îˆëŒè€ÇÃIDÅi-1Ç»ÇÁí«îˆÇµÇ»Ç¢Åj
        int targetId = -1;

        // í«îˆëŒè€ÇÃêwâc
        ProjectileTeam targetTeam = ProjectileTeam::Enemy;
    };

    struct MissileTarget
    {
        int id = -1;

        ProjectileTeam team =
            ProjectileTeam::Enemy;

        DirectX::SimpleMath::Vector3 position =
            DirectX::SimpleMath::Vector3::Zero;
    };

    void Update(
        float dt,
        const std::vector<MissileTarget>& targets
    );

    void SpawnBullet(
        const DirectX::SimpleMath::Vector3& position,
        const DirectX::SimpleMath::Vector3& velocity,
        float lifeTime,
        ProjectileTeam team
    );


    void SpawnMissile(
        const DirectX::SimpleMath::Vector3& position,
        const DirectX::SimpleMath::Vector3& velocity,
        float lifeTime,
        ProjectileTeam team,
        int targetId = -1
    );


    const std::vector<Missile>& GetMissiles() const
    {
        return m_missiles;
    }

    const std::vector<Bullet>& GetBullets() const
    {
        return m_bullets;
    }

    void RemoveBullet(std::size_t index);
    void RemoveMissile(std::size_t index);

private:
    std::vector<Bullet> m_bullets;
    std::vector<Missile> m_missiles;
};
