
#include "pch.h"
#include "GameWorld.h"
#include <string>
#include "../Systems/Collision/CollisionSystem.h"
#include "../Config/FlightTuning.h"

void GameWorld::Initialize(Stage::StageId stageId)
{
    // 使用するステージを設定
    m_stage.SelectStage(stageId);

    m_missionState = MissionState::Playing;

    using namespace DirectX::SimpleMath;

    // ステージごとの初期配置設定
    const auto& spawnSettings =
        m_stage.GetSpawnSettings();

    // プレイヤー初期化
    m_playerAircraft.Initialize(
        spawnSettings.playerStartPosition,
        Quaternion::Identity,
        FlightTuning::Aircraft::StartSpeed,
        1000000 // debug
    );

    m_playerCommand = AircraftCommand{};

    // =========================
    // Enemy Fighters Initialize
    // =========================

    m_enemyFighters.clear();

    const Aircraft& player = m_playerAircraft;

    for (const auto& offset : spawnSettings.enemyOffsets)
    {
        // 敵機を追加
        m_enemyFighters.emplace_back();

        EnemyFighter& enemy =
            m_enemyFighters.back();

        // 敵機の配置
        const DirectX::SimpleMath::Vector3 position =
            player.GetPosition()
            + player.GetForward() * offset.forward
            + player.GetRight() * offset.right
            + player.GetUp() * offset.up;

        // 敵戦闘機を初期化
        enemy.aircraft.Initialize(
            position,
            Quaternion::Identity,
            FlightTuning::EnemyAI::InitialSpeed,
            enemy.aircraft.GetMaxHP()
        );

        OutputDebugStringA(
            ("[Enemy Init] Speed: "
                + std::to_string(enemy.aircraft.GetSpeed())
                + " / Velocity: "
                + std::to_string(
                    enemy.aircraft.GetVelocity().Length()
                )
                + " / HP: "
                + std::to_string(enemy.aircraft.GetHP())
                + "\n").c_str()
        );

        // 敵AIを初期化
        enemy.ai.Initialize(enemy.aircraft);
    }


    // =========================
    // SAM Sites Initialize
    // =========================

    m_samSites.clear();

    // テスト用にSAMを1基生成
    m_samSites.emplace_back();

    // 仮の設置位置
    Vector3 samPosition =
        player.GetPosition()
        + player.GetForward() * spawnSettings.samForward
        + player.GetRight() * spawnSettings.samRight;

    // 地形への配置は後から調整
    samPosition.y = 0.0f;

    m_samSites.back().Initialize(
        samPosition
    );

    OutputDebugStringA(
        "[SAM] Site Initialized!\n"
    );

    // =========================
    // Terrain Initialize
    // =========================

    const auto& terrainSettings =
        m_stage.GetTerrainSettings();

    const bool terrainLoaded =
        m_terrain.LoadFromFile(
            terrainSettings.heightmapPath
        );


    if (terrainLoaded)
    {
        const uint32_t centerX =
            m_terrain.GetWidth() / 2;

        const uint32_t centerZ =
            m_terrain.GetHeight() / 2;

        const float centerHeight =
            m_terrain.GetNormalizedHeight(
                centerX,
                centerZ
            );

        OutputDebugStringA(
            ("[Terrain] Center Height: "
                + std::to_string(centerHeight)
                + "\n").c_str()
        );

        // =========================
        // Terrain Mesh Generation
        // =========================

        m_terrain.GenerateMesh(
            terrainSettings.gridResolution,
            terrainSettings.worldSize,
            terrainSettings.heightScale
        );

        // =========================
        // Enemy Spawn Height Adjustment
        // =========================

        for (auto& enemy : m_enemyFighters)
        {
            Vector3 position =
                enemy.aircraft.GetPosition();

            float groundHeight = 0.0f;

            if (!m_terrain.GetHeightAtWorld(
                position.x,
                position.z,
                groundHeight
            ))
            {
                continue;
            }

            const float minimumHeight =
                groundHeight + spawnSettings.enemySpawnClearance;

            if (position.y < minimumHeight)
            {
                position.y = minimumHeight;

                enemy.aircraft.SetPosition(position);

                // 移動後の位置を基準にAIを再初期化
                enemy.ai.Initialize(enemy.aircraft);
            }
        }


        // =========================
        // SAM Terrain Placement
        // =========================

        for (auto& sam : m_samSites)
        {
            Vector3 position =
                sam.GetPosition();

            float groundHeight = 0.0f;

            if (!m_terrain.GetHeightAtWorld(
                position.x,
                position.z,
                groundHeight
            ))
            {
                continue;
            }

            // 地表の高さに合わせる
            position.y =
                groundHeight + spawnSettings.samGroundOffset;

            // 地形に合わせた位置で再初期化
            sam.Initialize(position);

            OutputDebugStringA(
                ("[Terrain] SAM Ground Height: "
                    + std::to_string(groundHeight)
                    + " / SAM Y: "
                    + std::to_string(position.y)
                    + "\n").c_str()
            );
        }



        // =========================
        // Terrain Height Test
        // =========================

        float groundHeight = 0.0f;

        if (m_terrain.GetHeightAtWorld(
            0.0f,
            0.0f,
            groundHeight
        ))
        {
            const std::string message =
                "[Terrain] World(0, 0) Height: "
                + std::to_string(groundHeight)
                + "\n";

            OutputDebugStringA(message.c_str());
        }
        else
        {
            OutputDebugStringA(
                "[Terrain] Height Query Failed!\n"
            );
        }

    }
    else
    {
        OutputDebugStringA(
            "[Terrain] Heightmap initialization failed.\n"
        );
    }
}

void GameWorld::Update(float dt)
{
    using namespace DirectX::SimpleMath;

    // =========================
    // Player Movement
    // =========================

    // 移動前の位置を保存
    const Vector3 previousPosition =
        m_playerAircraft.GetPosition();

    m_playerAircraft.Update(dt, m_playerCommand);

    const Vector3 currentPosition =
        m_playerAircraft.GetPosition();

    // =========================
    // Player Terrain Collision
    // =========================

    if (!m_playerAircraft.IsDestroyed())
    {
        const Vector3 movement =
            currentPosition - previousPosition;

        const float travelDistance =
            movement.Length();

        // 仮の機体衝突半径
        constexpr float collisionRadius = 5.0f;

        // 高速移動時のすり抜け防止
        constexpr float sampleSpacing = 3.0f;

        const int sampleCount = std::max(
            1,
            static_cast<int>(
                std::ceil(
                    travelDistance / sampleSpacing
                )
                )
        );

        for (int i = 0; i <= sampleCount; ++i)
        {
            const float t =
                static_cast<float>(i)
                / static_cast<float>(sampleCount);

            // 移動経路上の位置を取得
            const Vector3 samplePosition =
                previousPosition + movement * t;

            float terrainHeight = 0.0f;

            if (!m_terrain.GetHeightAtWorld(
                samplePosition.x,
                samplePosition.z,
                terrainHeight
            ))
            {
                continue;
            }

            // 機体の下端が地面に接触したか
            const bool isColliding =
                samplePosition.y - collisionRadius
                <= terrainHeight;

            if (isColliding)
            {
                OutputDebugStringA(
                    "[Terrain] Player Aircraft Collided!\n"
                );

                // 機体を破壊
                m_playerAircraft.ApplyDamage(
                    m_playerAircraft.GetHP()
                );

                return;
            }
        }
    }

    // =========================
    // Enemy Lock On Candidates
    // =========================

    std::vector<LockOnCandidate> playerCandidates;

    // プレイヤーが生存している場合のみ対象にする
    if (!FlightTuning::EnemyAI::PatrolOnly &&
        !m_playerAircraft.IsDestroyed())
    {
        LockOnCandidate candidate{};

        // プレイヤー機のIDは0
        candidate.index = 0;
        candidate.position =
            m_playerAircraft.GetPosition();

        playerCandidates.push_back(candidate);
    }

    // =========================
    // Enemy Fighters Update
    // =========================

    for (auto& enemy : m_enemyFighters)
    {
        // 撃墜済みの敵機は更新しない
        if (enemy.aircraft.IsDestroyed())
        {
            continue;
        }

        // =========================
        // Enemy AI
        // =========================

        AircraftCommand command =
            enemy.ai.CreateCommand(
                enemy.aircraft,
                m_playerAircraft
            );


        // =========================
        // Enemy Terrain Avoidance
        // =========================

        const Vector3 enemyPosition =
            enemy.aircraft.GetPosition();

        const Vector3 enemyForward =
            enemy.aircraft.GetForward();

        const float enemySpeed =
            enemy.aircraft.GetSpeed();

        // 速度に応じて前方を確認する距離を変更
        const float lookAheadDistance =
            std::clamp(
                enemySpeed * 2.0f,
                80.0f,
                300.0f
            );

        // 回避開始と解除に少し余裕を持たせる
        const float safeClearance =
            enemy.avoidingTerrain
            ? 80.0f
            : 60.0f;

        bool shouldAvoidTerrain = false;

        // =========================
        // Current Ground Clearance
        // =========================

        float currentGroundHeight = 0.0f;

        if (m_terrain.GetHeightAtWorld(
            enemyPosition.x,
            enemyPosition.z,
            currentGroundHeight
        ))
        {
            const float currentClearance =
                enemyPosition.y - currentGroundHeight;

            if (currentClearance < safeClearance)
            {
                shouldAvoidTerrain = true;
            }
        }


        // 前方4地点の地形を確認
        constexpr int sampleCount = 4;

        for (int i = 1; i <= sampleCount; ++i)
        {
            const float t =
                static_cast<float>(i) /
                static_cast<float>(sampleCount);

            const Vector3 predictedPosition =
                enemyPosition
                + enemyForward * lookAheadDistance * t;

            float terrainHeight = 0.0f;

            if (!m_terrain.GetHeightAtWorld(
                predictedPosition.x,
                predictedPosition.z,
                terrainHeight
            ))
            {
                continue;
            }

            const float clearance =
                predictedPosition.y - terrainHeight;

            if (clearance < safeClearance)
            {
                shouldAvoidTerrain = true;
                break;
            }
        }

        // =========================
        // Override AI Steering
        // =========================

        if (shouldAvoidTerrain)
        {
            // 旋回を一旦抑える
            command.steerX = 0.0f;

            // 機首を上げて回避する
            command.steerY = 1.0f;
        }

        // 回避状態が切り替わったときだけログ出力
        if (enemy.avoidingTerrain != shouldAvoidTerrain)
        {
            OutputDebugStringA(
                shouldAvoidTerrain
                ? "[Enemy AI] Terrain Avoidance Start!\n"
                : "[Enemy AI] Terrain Avoidance End!\n"
            );
        }

        enemy.avoidingTerrain = shouldAvoidTerrain;

        // 移動前の位置を保存
        const Vector3 previousEnemyPosition =
            enemy.aircraft.GetPosition();

        enemy.aircraft.Update(dt, command);


        // =========================
        // Enemy Terrain Safety
        // =========================

        const Vector3 currentEnemyPosition =
            enemy.aircraft.GetPosition();

        const Vector3 movement =
            currentEnemyPosition - previousEnemyPosition;

        const float travelDistance =
            movement.Length();

        constexpr float collisionRadius = 5.0f;
        constexpr float sampleSpacing = 3.0f;

        // 緊急回避時に確保する余裕
        constexpr float emergencyClearance = 20.0f;

        const int sampleEnemyTerrainCount = std::max(
            1,
            static_cast<int>(
                std::ceil(travelDistance / sampleSpacing)
                )
        );

        float safeAltitude = currentEnemyPosition.y;

        for (int i = 0; i <= sampleEnemyTerrainCount; ++i)
        {
            const float t =
                static_cast<float>(i)
                / static_cast<float>(sampleEnemyTerrainCount);

            const Vector3 samplePosition =
                previousEnemyPosition + movement * t;

            float terrainHeight = 0.0f;

            if (!m_terrain.GetHeightAtWorld(
                samplePosition.x,
                samplePosition.z,
                terrainHeight
            ))
            {
                continue;
            }

            // 移動経路上で地形への衝突を検知
            if (samplePosition.y - collisionRadius
                <= terrainHeight)
            {
                safeAltitude = std::max(
                    safeAltitude,
                    terrainHeight
                    + collisionRadius
                    + emergencyClearance
                );
            }
        }

        // =========================
        // Emergency Recovery
        // =========================

        if (safeAltitude > currentEnemyPosition.y)
        {
            Vector3 correctedPosition =
                currentEnemyPosition;

            correctedPosition.y = safeAltitude;

            enemy.aircraft.SetPosition(correctedPosition);

            // 次のフレームも上昇回避を優先
            enemy.avoidingTerrain = true;

            OutputDebugStringA(
                "[Enemy AI] Emergency Terrain Recovery!\n"
            );
        }

        // 破壊された敵機は武装更新を行わない
        if (enemy.aircraft.IsDestroyed())
        {
            continue;
        }

        // =========================
        // Enemy Weapon
        // =========================

        WeaponFireContext fireContext{};

        const DirectX::SimpleMath::Vector3 forward =
            enemy.aircraft.GetForward();

        // 機銃の発射位置
        constexpr float muzzleOffset = 3.0f;

        fireContext.position =
            enemy.aircraft.GetPosition()
            + forward * muzzleOffset;

        fireContext.direction = forward;

        // 現在の簡易速度計算
        fireContext.platformVelocity =
            forward * enemy.aircraft.GetSpeed();

        // 敵側の弾丸として登録
        fireContext.team = ProjectileTeam::Enemy;

        // 敵機固有のWeaponSystemを更新
        enemy.weapons.UpdateGun(
            dt,
            command.fireGun,
            fireContext,
            m_projectileSystem
        );


        // =========================
        // Enemy Missile Lock On
        // =========================

        // 敵戦闘機のロックオン角度は仮に90度
        constexpr float enemyLockAlignment = 0.0f;

        // プレイヤー機に対するロックオンを更新
        enemy.weapons.UpdateLockOn(
            dt,
            fireContext,
            playerCandidates,
            enemyLockAlignment
        );

        // =========================
        // Enemy Missile Fire
        // =========================

        // ロックオン完了時に発射を要求
        const bool fireMissile =
            !FlightTuning::EnemyAI::PatrolOnly &&
            enemy.weapons.IsLockOnComplete();

        enemy.weapons.UpdateMissile(
            dt,
            fireMissile,
            fireContext,
            m_projectileSystem
        );

    }


    // =========================
    // Player Weapon Update
    // =========================

    const Aircraft& aircraft = m_playerAircraft;

    const DirectX::SimpleMath::Vector3 forward =
        aircraft.GetForward();

    // 発射位置（後から調整可能）
    constexpr float muzzleOffset = 3.0f;

    WeaponFireContext fireContext{};

    fireContext.position =
        aircraft.GetPosition()
        + forward * muzzleOffset;

    fireContext.direction = forward;
    fireContext.team = ProjectileTeam::Player;

    // 現在の機銃挙動を維持するため、
    // 機首方向と機体速度から計算
    fireContext.platformVelocity =
        forward * aircraft.GetSpeed();

    // =========================
    // Player Gun Muzzle Position
    // =========================

    // 機体ローカル座標での発射位置
    const DirectX::SimpleMath::Vector3 gunLocalOffset(
        0.0f,   // X : 左右
        -0.6f,  // Y : 上下
        2.0f    // Z : 前後
    );

    // 機銃専用の発射情報
    WeaponFireContext gunContext = fireContext;

    // 機体の向きに合わせて発射位置を計算
    gunContext.position =
        aircraft.GetPosition()
        + aircraft.GetRight() * gunLocalOffset.x
        + aircraft.GetUp() * gunLocalOffset.y
        + forward * gunLocalOffset.z;

    // 機銃発射
    m_weaponSystem.UpdateGun(
        dt,
        m_playerCommand.fireGun,
        gunContext,
        m_projectileSystem
    );


    // =========================
    // Player Lock On
    // =========================

    std::vector<LockOnCandidate> candidates;

    const auto& enemies = m_enemyFighters;

    for (std::size_t i = 0; i < enemies.size(); ++i)
    {
        const Aircraft& enemyAircraft =
            enemies[i].aircraft;

        // 撃墜済みの敵機は対象外
        if (enemyAircraft.IsDestroyed())
        {
            continue;
        }

        LockOnCandidate candidate{};

        candidate.index = static_cast<int>(i);
        candidate.position = enemyAircraft.GetPosition();

        candidates.push_back(candidate);
    }


    // =========================
    // SAM Lock On Candidates
    // =========================

    // SAMのIDは敵戦闘機数から開始
    const std::size_t samIdOffset =
        m_enemyFighters.size();

    for (std::size_t i = 0; i < m_samSites.size(); ++i)
    {
        const SAMSite& sam = m_samSites[i];

        if (sam.IsDestroyed())
        {
            continue;
        }

        LockOnCandidate candidate{};

        candidate.index =
            static_cast<int>(samIdOffset + i);

        // 発射台の少し上を狙う
        candidate.position =
            sam.GetPosition()
            + DirectX::SimpleMath::Vector3::Up * 3.0f;

        candidates.push_back(candidate);
    }


    // 新しいWeaponSystemでロックオンを更新
    m_weaponSystem.UpdateLockOn(
        dt,
        fireContext,
        candidates
    );


    m_weaponSystem.UpdateMissile(
        dt,
        m_playerCommand.fireMissile,
        fireContext,
        m_projectileSystem
    );



    // =========================
    // Missile Target Information
    // =========================

    std::vector<ProjectileSystem::MissileTarget> missileTargets;

    // プレイヤー機
    if (!m_playerAircraft.IsDestroyed())
    {
        ProjectileSystem::MissileTarget target{};

        target.id = 0;
        target.team = ProjectileTeam::Player;
        target.position = m_playerAircraft.GetPosition();

        missileTargets.push_back(target);
    }

    // 敵戦闘機
    for (std::size_t i = 0;
        i < m_enemyFighters.size();
        ++i)
    {
        const Aircraft& enemyAircraft =
            m_enemyFighters[i].aircraft;

        if (enemyAircraft.IsDestroyed())
        {
            continue;
        }

        ProjectileSystem::MissileTarget target{};

        // LockOnCandidateのindexと対応
        target.id = static_cast<int>(i);
        target.team = ProjectileTeam::Enemy;
        target.position = enemyAircraft.GetPosition();

        missileTargets.push_back(target);
    }


    // =========================
    // SAM Missile Targets
    // =========================

    for (std::size_t i = 0; i < m_samSites.size(); ++i)
    {
        const SAMSite& sam = m_samSites[i];

        if (sam.IsDestroyed())
        {
            continue;
        }

        ProjectileSystem::MissileTarget target{};

        // LockOnCandidateと同じID
        target.id = static_cast<int>(
            m_enemyFighters.size() + i
            );

        target.team = ProjectileTeam::Enemy;

        target.position =
            sam.GetPosition()
            + DirectX::SimpleMath::Vector3::Up * 3.0f;

        missileTargets.push_back(target);
    }



    // =========================
    // SAM Sites Update
    // =========================

    // プレイヤーが生存している場合のみ索敵
    if (!m_playerAircraft.IsDestroyed())
    {
        const auto playerPosition =
            m_playerAircraft.GetPosition();

        for (auto& sam : m_samSites)
        {
            if (sam.IsDestroyed())
            {
                continue;
            }

            sam.Update(
                dt,
                playerPosition,
                m_projectileSystem
            );
        }
    }

    // =========================
    // Projectile Update
    // =========================

    m_projectileSystem.Update(
        dt,
        missileTargets
    );


    // =========================
    // Projectile Terrain Collision
    // =========================

    // 弾丸・ミサイル共通の地形判定
    const auto intersectsTerrain =
        [this](
            const Vector3& start,
            const Vector3& end,
            float radius
            ) -> bool
        {
            const Vector3 movement =
                end - start;

            const float travelDistance =
                movement.Length();

            // 移動経路を一定間隔で確認
            constexpr float sampleSpacing = 3.0f;

            const int sampleCount = std::max(
                1,
                static_cast<int>(
                    std::ceil(
                        travelDistance / sampleSpacing
                    )
                    )
            );

            for (int i = 0; i <= sampleCount; ++i)
            {
                const float t =
                    static_cast<float>(i)
                    / static_cast<float>(sampleCount);

                const Vector3 samplePosition =
                    start + movement * t;

                float terrainHeight = 0.0f;

                if (!m_terrain.GetHeightAtWorld(
                    samplePosition.x,
                    samplePosition.z,
                    terrainHeight
                ))
                {
                    continue;
                }

                if (samplePosition.y - radius
                    <= terrainHeight)
                {
                    return true;
                }
            }

            return false;
        };


    // =========================
    // Bullet vs Terrain
    // =========================

    const auto& terrainCheckBullets =
        m_projectileSystem.GetBullets();

    // 後ろから削除してインデックスのずれを防止
    for (std::size_t i = terrainCheckBullets.size();
        i > 0;
        --i)
    {
        const std::size_t bulletIndex = i - 1;

        const auto& bullet =
            terrainCheckBullets[bulletIndex];

        constexpr float bulletRadius = 0.3f;

        if (intersectsTerrain(
            bullet.previousPosition,
            bullet.position,
            bulletRadius
        ))
        {
            m_projectileSystem.RemoveBullet(
                bulletIndex
            );

#ifdef _DEBUG
            // 最初の1回だけログを表示
            static bool loggedBulletHit = false;

            if (!loggedBulletHit)
            {
                OutputDebugStringA(
                    "[Terrain] Bullet Hit Terrain!\n"
                );

                loggedBulletHit = true;
            }
#endif
        }
    }


    // =========================
    // Missile vs Terrain
    // =========================

    const auto& terrainCheckMissiles =
        m_projectileSystem.GetMissiles();

    for (std::size_t i = terrainCheckMissiles.size();
        i > 0;
        --i)
    {
        const std::size_t missileIndex = i - 1;

        const auto& missile =
            terrainCheckMissiles[missileIndex];

        constexpr float missileRadius = 1.0f;

        if (intersectsTerrain(
            missile.previousPosition,
            missile.position,
            missileRadius
        ))
        {
            m_projectileSystem.RemoveMissile(
                missileIndex
            );

#ifdef _DEBUG
            // 最初の1回だけログを表示
            static bool loggedMissileHit = false;

            if (!loggedMissileHit)
            {
                OutputDebugStringA(
                    "[Terrain] Missile Hit Terrain!\n"
                );

                loggedMissileHit = true;
            }
#endif
        }
    }


    // =========================
    // Player Bullet Collision
    // =========================

    // 仮の敵機当たり判定半径
    constexpr float enemyHitRadius = 6.0f;

    const auto& bullets =
        m_projectileSystem.GetBullets();

    // 後ろから処理すると削除時のインデックスずれを防げる
    for (std::size_t i = bullets.size(); i > 0; --i)
    {
        const std::size_t bulletIndex = i - 1;

        // 削除時の参照無効化を避けるためコピー
        const auto bullet = bullets[bulletIndex];


        // =========================
        // Enemy Bullet -> Player
        // =========================

        if (bullet.team == ProjectileTeam::Enemy)
        {
            if (!m_playerAircraft.IsDestroyed())
            {
                constexpr float playerHitRadius = 6.0f;
                constexpr int enemyBulletDamage = 10;

                const bool isHit =
                    CollisionSystem::IntersectsSegmentSphere(
                        bullet.previousPosition,
                        bullet.position,
                        m_playerAircraft.GetPosition(),
                        playerHitRadius
                    );

                if (isHit)
                {
                    m_playerAircraft.ApplyDamage(
                        enemyBulletDamage
                    );

                    OutputDebugStringA(
                        ("[Player] HP: "
                            + std::to_string(
                                m_playerAircraft.GetHP()
                            )
                            + "\n").c_str()
                    );

                    if (m_playerAircraft.IsDestroyed())
                    {
                        OutputDebugStringA(
                            "[Player] Aircraft Destroyed!\n"
                        );
                    }

                    m_projectileSystem.RemoveBullet(
                        bulletIndex
                    );
                }
            }

            // 敵弾は敵戦闘機と衝突判定しない
            continue;
        }


        // 敵側の弾丸は敵戦闘機への命中判定を行わない
        if (bullet.team != ProjectileTeam::Player)
        {
            continue;
        }


        for (auto& enemy : m_enemyFighters)
        {
            // 撃墜済みの敵機は判定しない
            if (enemy.aircraft.IsDestroyed())
            {
                continue;
            }

            const bool isHit =
                CollisionSystem::IntersectsSegmentSphere(
                    bullet.previousPosition,
                    bullet.position,
                    enemy.aircraft.GetPosition(),
                    enemyHitRadius
                );

            if (!isHit)
            {
                continue;
            }


            // =========================
            // Enemy Damage
            // =========================

            constexpr int bulletDamage = 10;

            enemy.aircraft.ApplyDamage(bulletDamage);

            // HP確認
            OutputDebugStringA(
                ("[Collision] Enemy HP: "
                    + std::to_string(enemy.aircraft.GetHP())
                    + "\n").c_str()
            );

            // 撃墜判定
            if (enemy.aircraft.IsDestroyed())
            {
                OutputDebugStringA(
                    "[Enemy] Aircraft Destroyed!\n"
                );
            }

            // 命中した弾丸を削除
            m_projectileSystem.RemoveBullet(bulletIndex);

            break;

        }
    }


    // =========================
    // Player Missile Collision
    // =========================

    constexpr float missileHitRadius = 6.0f;
    constexpr int missileDamage = 50;

    const auto& missiles =
        m_projectileSystem.GetMissiles();

    // 削除時のインデックスずれを防ぐため逆順
    for (std::size_t i = missiles.size(); i > 0; --i)
    {
        const std::size_t missileIndex = i - 1;

        // 削除による参照無効化を避けるためコピー
        const auto missile = missiles[missileIndex];


        // =========================
        // Enemy Missile -> Player
        // =========================

        if (missile.team == ProjectileTeam::Enemy)
        {
            // プレイヤーが生存している場合のみ判定
            if (!m_playerAircraft.IsDestroyed())
            {
                constexpr float playerMissileHitRadius = 6.0f;
                constexpr int enemyMissileDamage = 50;

                const bool isHit =
                    CollisionSystem::IntersectsSegmentSphere(
                        missile.previousPosition,
                        missile.position,
                        m_playerAircraft.GetPosition(),
                        playerMissileHitRadius
                    );

                if (isHit)
                {
                    // プレイヤーにダメージ
                    m_playerAircraft.ApplyDamage(
                        enemyMissileDamage
                    );

                    // HPログ
                    OutputDebugStringA(
                        ("[Missile] Player HP: "
                            + std::to_string(
                                m_playerAircraft.GetHP()
                            )
                            + "\n").c_str()
                    );

                    // 撃墜判定
                    if (m_playerAircraft.IsDestroyed())
                    {
                        OutputDebugStringA(
                            "[Missile] Player Destroyed!\n"
                        );
                    }

                    // 命中したミサイルを削除
                    m_projectileSystem.RemoveMissile(
                        missileIndex
                    );
                }
            }

            // 敵ミサイルは敵戦闘機との判定を行わない
            continue;
        }


        // 今回はプレイヤーのミサイルのみ判定
        if (missile.team != ProjectileTeam::Player)
        {
            continue;
        }

        for (auto& enemy : m_enemyFighters)
        {
            // 撃墜済みの敵機は対象外
            if (enemy.aircraft.IsDestroyed())
            {
                continue;
            }

            const bool isHit =
                CollisionSystem::IntersectsSegmentSphere(
                    missile.previousPosition,
                    missile.position,
                    enemy.aircraft.GetPosition(),
                    missileHitRadius
                );

            if (!isHit)
            {
                continue;
            }

            // =========================
            // Missile Damage
            // =========================

            enemy.aircraft.ApplyDamage(missileDamage);

            OutputDebugStringA(
                ("[Missile] Enemy HP: "
                    + std::to_string(enemy.aircraft.GetHP())
                    + "\n").c_str()
            );

            if (enemy.aircraft.IsDestroyed())
            {
                OutputDebugStringA(
                    "[Missile] Enemy Destroyed!\n"
                );
            }

            // 命中したミサイルを削除
            m_projectileSystem.RemoveMissile(
                missileIndex
            );

            // 1発で複数の敵機に命中させない
            break;
        }
    }


    // =========================
    // Player Bullet -> SAM
    // =========================

    constexpr float samHitRadius = 6.0f;
    constexpr int samBulletDamage = 10;

    const auto& samBullets =
        m_projectileSystem.GetBullets();

    // 削除に備えて逆順で処理
    for (std::size_t i = samBullets.size(); i > 0; --i)
    {
        const std::size_t bulletIndex = i - 1;
        const auto bullet = samBullets[bulletIndex];

        // プレイヤーの弾丸のみ判定
        if (bullet.team != ProjectileTeam::Player)
        {
            continue;
        }

        for (auto& sam : m_samSites)
        {
            if (sam.IsDestroyed())
            {
                continue;
            }

            const bool isHit =
                CollisionSystem::IntersectsSegmentSphere(
                    bullet.previousPosition,
                    bullet.position,
                    sam.GetPosition(),
                    samHitRadius
                );

            if (!isHit)
            {
                continue;
            }

            // ダメージ
            sam.ApplyDamage(samBulletDamage);

            OutputDebugStringA(
                ("[SAM] Bullet Hit! HP: "
                    + std::to_string(sam.GetHP())
                    + "\n").c_str()
            );

            if (sam.IsDestroyed())
            {
                OutputDebugStringA(
                    "[SAM] Destroyed!\n"
                );
            }

            // 命中した弾丸を削除
            m_projectileSystem.RemoveBullet(bulletIndex);

            break;
        }
    }

    // =========================
    // Player Missile -> SAM
    // =========================

    constexpr int samMissileDamage = 50;

    const auto& samMissiles =
        m_projectileSystem.GetMissiles();

    for (std::size_t i = samMissiles.size(); i > 0; --i)
    {
        const std::size_t missileIndex = i - 1;
        const auto missile = samMissiles[missileIndex];

        // プレイヤーのミサイルのみ判定
        if (missile.team != ProjectileTeam::Player)
        {
            continue;
        }

        for (auto& sam : m_samSites)
        {
            if (sam.IsDestroyed())
            {
                continue;
            }

            const bool isHit =
                CollisionSystem::IntersectsSegmentSphere(
                    missile.previousPosition,
                    missile.position,
                    sam.GetPosition(),
                    samHitRadius
                );

            if (!isHit)
            {
                continue;
            }

            // ミサイルダメージ
            sam.ApplyDamage(samMissileDamage);

            OutputDebugStringA(
                ("[SAM] Missile Hit! HP: "
                    + std::to_string(sam.GetHP())
                    + "\n").c_str()
            );

            if (sam.IsDestroyed())
            {
                OutputDebugStringA(
                    "[SAM] Destroyed!\n"
                );
            }

            // 命中したミサイルを削除
            m_projectileSystem.RemoveMissile(missileIndex);

            break;
        }
    }
}


void GameWorld::EvaluateMission()
{
    // 終了済みのミッションは再判定しない
    if (m_missionState != MissionState::Playing)
    {
        return;
    }

    // ステージのミッション条件で判定
    m_missionState = m_stage.EvaluateMission(
        m_playerAircraft.IsDestroyed(),
        GetRemainingEnemyCount()
    );
}