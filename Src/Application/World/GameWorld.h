
#pragma once

#include "Aircraft/Aircraft.h"
#include "Aircraft/AircraftCommand.h"
#include "SAM/SAMSite.h"
#include "Stage/Stage.h"
#include "Terrain/HeightmapTerrain.h"

#include "../Systems/Weapon/WeaponSystem.h"
#include "../Systems/Projectile/ProjectileSystem.h"
#include "../Controllers/EnemyAI/EnemyAIController.h"


class GameWorld
{
public:

    using MissionState = Stage::MissionState;

    struct EnemyFighter
    {
        Aircraft aircraft;
        EnemyAIController ai;
        WeaponSystem weapons;
        bool avoidingTerrain = false;
    };


    GameWorld() = default;
    ~GameWorld() = default;

    void Initialize(Stage::StageId stageId);
    void Update(float dt);

    void EvaluateMission();

    MissionState GetMissionState() const
    {
        return m_missionState;
    }

    // =========================
    // Debug Mission Result
    // =========================

    void DebugForceMissionResult(MissionState state)
    {
        // 終了済みのミッションは変更しない
        if (m_missionState != MissionState::Playing)
        {
            return;
        }

        // Clear / Failed のみ許可する
        if (state != MissionState::Clear &&
            state != MissionState::Failed)
        {
            return;
        }

        m_missionState = state;
    }

    const Aircraft& GetPlayerAircraft() const
    {
        return m_playerAircraft;
    }

    void SetPlayerCommand(const AircraftCommand& command)
    {
        m_playerCommand = command;
    }


    const ProjectileSystem& GetProjectileSystem() const
    {
        return m_projectileSystem;
    }


    const std::vector<EnemyFighter>& GetEnemyFighters() const
    {
        return m_enemyFighters;
    }


    int GetRemainingEnemyCount() const
    {
        int count = 0;

        for (const auto& enemy : m_enemyFighters)
        {
            if (!enemy.aircraft.IsDestroyed())
            {
                ++count;
            }
        }

        return count;
    }


    int GetPlayerLockOnTargetIndex() const
    {
        return m_weaponSystem.GetLockOnTargetIndex();
    }

    bool IsPlayerLockOnComplete() const
    {
        return m_weaponSystem.IsLockOnComplete();
    }

    const std::vector<SAMSite>& GetSAMSites() const
    {
        return m_samSites;
    }

    const HeightmapTerrain& GetTerrain() const
    {
        return m_terrain;
    }

    const Stage::TerrainSettings& GetTerrainSettings() const
    {
        return m_stage.GetTerrainSettings();
    }


private:
    MissionState m_missionState =
        MissionState::Playing;

    // 新しいAircraftの動作確認用
    Aircraft m_playerAircraft;

    AircraftCommand m_playerCommand{};

    // Enemy Aircraft
    std::vector<EnemyFighter> m_enemyFighters;

    // 武装の発射制御
    WeaponSystem m_weaponSystem;

    // 弾丸の生成・移動・寿命管理
    ProjectileSystem m_projectileSystem;

    // 地対空ミサイル発射台
    std::vector<SAMSite> m_samSites;


    // ステージ設定
    Stage m_stage;

    // ハイトマップ地形
    HeightmapTerrain m_terrain;
};
