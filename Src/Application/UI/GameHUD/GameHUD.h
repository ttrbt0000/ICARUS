#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <SpriteBatch.h>
#include <SimpleMath.h>
#include <vector>

// Radar positions are 2D offsets from the radar center.
// heightDiff > 0: above the player, heightDiff <= 0: below/same height.
struct RadarEnemyInfo
{
    DirectX::SimpleMath::Vector2 position =
        DirectX::SimpleMath::Vector2::Zero;
    float heightDiff = 0.0f;
};

// HUD is a UI class, not a world GameObject.
class GameHUD
{
public:
    GameHUD() = default;
    ~GameHUD() = default;

    void Init(ID3D11Device* device);
    void DrawSprite(DirectX::SpriteBatch* spriteBatch);

    void OnWindowSizeChanged(
        float width,
        float height
    );

    // Mouse aiming point (white crosshair).
    void SetCrosshairPosition(
        const DirectX::SimpleMath::Vector2& position)
    {
        m_crosshairPosition = position;
    }

    // Aircraft forward direction (cyan reticle).
    void SetReticlePosition(
        const DirectX::SimpleMath::Vector2& position)
    {
        m_reticlePosition = position;
    }

    // Lock-on target marker (white while acquiring, red when complete).
    void SetLockTargetPosition(
        const DirectX::SimpleMath::Vector2& position)
    {
        m_lockTargetPosition = position;
        m_hasLockTarget = true;
    }

    void ClearLockTarget()
    {
        m_hasLockTarget = false;
    }

    void SetLockComplete(bool complete)
    {
        m_isLockComplete = complete;
    }

    void SetRadarEnemies(const std::vector<RadarEnemyInfo>& enemies)
    {
        m_radarEnemies = enemies;
    }

    // Game flight speed (assuming 1 world unit per second = 1 m/s).
    // Convert to knots for the displayed airspeed-like value.
    void SetSpeed(float speed);

private:
    void DrawNumber(
        DirectX::SpriteBatch* spriteBatch,
        int number,
        const DirectX::SimpleMath::Vector2& position,
        float scale);

    // =========================
    // Screen Size
    // =========================

    float m_screenWidth = 1280.0f;
    float m_screenHeight = 720.0f;

    // UIÇÃägëÂÅEèkè¨î{ó¶
    float m_uiScale = 1.0f;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_reticleTexture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_radarTexture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_enemyHeightTexture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_numberTexture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_speedTexture;

    DirectX::SimpleMath::Vector2 m_crosshairPosition =
        DirectX::SimpleMath::Vector2(640.0f, 360.0f);
    DirectX::SimpleMath::Vector2 m_reticlePosition =
        DirectX::SimpleMath::Vector2(640.0f, 360.0f);

    DirectX::SimpleMath::Vector2 m_lockTargetPosition =
        DirectX::SimpleMath::Vector2::Zero;
    bool m_hasLockTarget = false;
    bool m_isLockComplete = false;

    std::vector<RadarEnemyInfo> m_radarEnemies;
    int m_speedKnots = 0;
};
