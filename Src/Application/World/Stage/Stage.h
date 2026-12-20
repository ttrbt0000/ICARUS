
#pragma once

#include <array>
#include <cstdint>

class Stage
{
public:
    enum class StageId
    {
        Stage01,
        Stage02
    };


    void SelectStage(StageId stageId)
    {
        // 前の設定をリセット
        m_terrainSettings = TerrainSettings{};
        m_spawnSettings = SpawnSettings{};


        switch (stageId)
        {
        case StageId::Stage01:
            m_terrainSettings.heightmapPath =
                L"Assets/Textures/Terrain/Heightmap05.png";

            m_terrainSettings.heightScale = 300.0f;

            m_terrainSettings.groundColor = {
                0.50f, 0.37f, 0.26f, 1.0f
			};

            m_terrainSettings.rockColor = {
                0.63f, 0.42f, 0.28f, 1.0f
            };

            // Terrain Rock Texture
            m_terrainSettings.rockTexturePath =
                L"Assets/Textures/Terrain/CanyonRock.png";

            m_terrainSettings.rockTextureScale = 0.025f;

            // Terrain Ground Texture
            m_terrainSettings.groundTexturePath =
                L"Assets/Textures/Terrain/CanyonGround.png";

            m_terrainSettings.groundTextureScale = 0.04f;

            // 峡谷ステージ
            m_spawnSettings.playerStartPosition =
            { 0.0f, 150.0f, 0.0f };

            break;

        case StageId::Stage02:
            m_terrainSettings.heightmapPath =
                L"Assets/Textures/Terrain/Heightmap01.png";

            m_terrainSettings.heightScale = 350.0f;

            m_terrainSettings.groundColor = {
                0.22f, 0.34f, 0.18f, 1.0f
            };

            m_terrainSettings.rockColor = {
                0.42f, 0.40f, 0.36f, 1.0f
            };

            // Terrain Rock Texture
            m_terrainSettings.rockTexturePath =
                L"Assets/Textures/Terrain/MountainRock.png";

            m_terrainSettings.rockTextureScale = 0.0125f;

            // Terrain Ground Texture
            m_terrainSettings.groundTexturePath =
                L"Assets/Textures/Terrain/MountainGround.png";

            m_terrainSettings.groundTextureScale = 0.02f;

            // 山岳ステージ（仮の開始位置）
            m_spawnSettings.playerStartPosition =
            { 0.0f, 50.0f, 0.0f };

            break;
        }

    }


    // =========================
    // Terrain Settings
    // =========================

    struct TerrainSettings
    {
        const wchar_t* heightmapPath =
            L"Assets/Textures/Terrain/Heightmap04.png";

        std::uint32_t gridResolution = 129;

        float worldSize = 2000.0f;

        float heightScale =300.0f;

        // Terrain Appearance

        // 草地・地表の基本色
        DirectX::XMFLOAT4 groundColor = {
            0.22f, 0.34f, 0.18f, 1.0f
        };

        // 岩肌の基本色
        DirectX::XMFLOAT4 rockColor = {
            0.42f, 0.40f, 0.36f, 1.0f
        };

        // =========================
        // Terrain Rock Texture
        // =========================

        const wchar_t* rockTexturePath = nullptr;

        float rockTextureScale = 0.08f;

        // =========================
        // Terrain Ground Texture
        // =========================

        const wchar_t* groundTexturePath = nullptr;

        float groundTextureScale = 0.02f;
    };

    // =========================
    // Mission State
    // =========================

    enum class MissionState
    {
        Playing,
        Clear,
        Failed
    };

    // =========================
    // Mission Evaluation
    // =========================

    MissionState EvaluateMission(
        bool playerDestroyed,
        int remainingEnemyCount
    ) const
    {
        // プレイヤーが破壊された場合
        if (playerDestroyed)
        {
            return MissionState::Failed;
        }

        // 敵戦闘機をすべて破壊した場合
        if (remainingEnemyCount == 0)
        {
            return MissionState::Clear;
        }

        return MissionState::Playing;
    }


    // =========================
    // Spawn Settings
    // =========================

    struct SpawnOffset
    {
        float forward;
        float right;
        float up;
    };

    struct SpawnSettings
    {
        // Player Aircraft
        DirectX::SimpleMath::Vector3 playerStartPosition =
            DirectX::SimpleMath::Vector3(
                0.0f, 150.0f, 0.0f
            );

        // Enemy Fighters
        std::array<SpawnOffset, 3> enemyOffsets{ {
            { 120.0f,  15.0f, 10.0f },
            { 170.0f, -60.0f, 30.0f },
            { 220.0f,  80.0f, 50.0f }
        } };

        // SAM Site
        float samForward = 250.0f;
        float samRight = 80.0f;

        // Terrain Clearance
        float enemySpawnClearance = 50.0f;
        float samGroundOffset = 3.0f;
    };

    // =========================
    // Getters
    // =========================

    const TerrainSettings& GetTerrainSettings() const
    {
        return m_terrainSettings;
    }

    const SpawnSettings& GetSpawnSettings() const
    {
        return m_spawnSettings;
    }

private:

    TerrainSettings m_terrainSettings{};
    SpawnSettings m_spawnSettings{};
};
