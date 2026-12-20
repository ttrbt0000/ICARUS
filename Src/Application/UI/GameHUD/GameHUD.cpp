#include "pch.h"
#include "GameHUD.h"

#include "../../Config/FlightTuning.h"
#include <WICTextureLoader.h>
#include <algorithm>
#include <cmath>

using namespace DirectX;
using namespace DirectX::SimpleMath;

void GameHUD::Init(ID3D11Device* device)
{
    if (!device)
    {
        return;
    }

    auto load = [device](
        const wchar_t* path,
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& texture,
        const char* failureMessage)
        {
            if (FAILED(DirectX::CreateWICTextureFromFile(
                device,
                path,
                nullptr,
                texture.GetAddressOf())))
            {
                OutputDebugStringA(failureMessage);
            }
        };

    load(
        L"Assets/Textures/UI/GameHUD/crosshair086.png",
        m_reticleTexture,
        "[HUD] Crosshair/reticle texture load failed.\n");

    load(
        L"Assets/Textures/UI/GameHUD/Radar.png",
        m_radarTexture,
        "[HUD] Radar texture load failed.\n");

    load(
        L"Assets/Textures/UI/GameHUD/EnemyHeight.png",
        m_enemyHeightTexture,
        "[HUD] Enemy height texture load failed.\n");

    load(
        L"Assets/Textures/UI/GameHUD/Numbers.png",
        m_numberTexture,
        "[HUD] Numbers texture load failed.\n");

    load(
        L"Assets/Textures/UI/GameHUD/Speed.png",
        m_speedTexture,
        "[HUD] Speed label texture load failed.\n");
}

// =========================
// Window Resize
// =========================

void GameHUD::OnWindowSizeChanged(
    float width,
    float height
)
{
    if (width <= 0.0f || height <= 0.0f)
    {
        return;
    }

    m_screenWidth = width;
    m_screenHeight = height;

    m_uiScale = std::min(
        m_screenWidth / FlightTuning::Screen::Width,
        m_screenHeight / FlightTuning::Screen::Height
    );
}

void GameHUD::SetSpeed(float speed)
{
    // Assuming game speed is expressed in meters per second.
    // 1 m/s = 1.943844 knots. This is display-only; physics are unchanged.
    constexpr float metersPerSecondToKnots = 1.943844f;
    const float speedKnots =
        std::max(speed, 0.0f) * metersPerSecondToKnots;
    m_speedKnots = std::clamp(
        static_cast<int>(std::lround(speedKnots)),
        0, 999);
}

void GameHUD::DrawSprite(
    DirectX::SpriteBatch* spriteBatch
)
{
    if (!spriteBatch)
    {
        return;
    }

    const float uiScale = m_uiScale;

    // =========================
    // Crosshair (mouse aim)
    // =========================

    if (m_reticleTexture)
    {
        spriteBatch->Draw(
            m_reticleTexture.Get(),
            m_crosshairPosition,
            nullptr,
            Colors::White,
            0.0f,
            Vector2(32.0f, 32.0f),
            1.0f * uiScale
        );
    }

    // =========================
    // Reticle (aircraft forward)
    // =========================

    if (m_reticleTexture)
    {
        spriteBatch->Draw(
            m_reticleTexture.Get(),
            m_reticlePosition,
            nullptr,
            Colors::Cyan,
            0.0f,
            Vector2(32.0f, 32.0f),
            0.6f * uiScale
        );
    }

    // =========================
    // Lock-on target marker
    // =========================

    if (m_hasLockTarget && m_reticleTexture)
    {
        const DirectX::XMVECTORF32 lockColor =
            m_isLockComplete
            ? Colors::Red
            : Colors::White;

        spriteBatch->Draw(
            m_reticleTexture.Get(),
            m_lockTargetPosition,
            nullptr,
            lockColor,
            0.0f,
            Vector2(32.0f, 32.0f),
            FlightTuning::HUD::LockMarkerScale
            * uiScale
        );
    }

    // =========================
    // Radar background
    // =========================

    const Vector2 radarCenter(
        m_screenWidth - 140.0f * uiScale,
        140.0f * uiScale
    );

    if (m_radarTexture)
    {
        spriteBatch->Draw(
            m_radarTexture.Get(),
            radarCenter,
            nullptr,
            Colors::White,
            0.0f,
            Vector2(128.0f, 128.0f),
            0.75f * uiScale
        );
    }

    // =========================
    // Radar markers
    // =========================

    if (m_enemyHeightTexture)
    {
        constexpr float radarRadius =
            FlightTuning::HUD::RadarRadius;

        const Vector2 markerOrigin(
            32.0f,
            32.0f
        );

        for (const RadarEnemyInfo& enemy :
            m_radarEnemies)
        {
            Vector2 radarPos =
                enemy.position;

            const float distance =
                radarPos.Length();

            if (distance > radarRadius &&
                distance > 0.0f)
            {
                radarPos *=
                    radarRadius / distance;
            }

            const float rotation =
                (enemy.heightDiff < 0.0f)
                ? XM_PI
                : 0.0f;

            spriteBatch->Draw(
                m_enemyHeightTexture.Get(),
                radarCenter + radarPos * uiScale,
                nullptr,
                Colors::White,
                rotation,
                markerOrigin,
                0.5f * uiScale
            );
        }
    }

    // =========================
    // Speed: always show 3 digits (knots)
    // =========================

    const Vector2 speedLabelPos(
        m_screenWidth - 360.0f * uiScale,
        m_screenHeight - 70.0f * uiScale
    );

    const Vector2 speedNumberPos(
        m_screenWidth - 130.0f * uiScale,
        m_screenHeight - 70.0f * uiScale
    );

    const float speedScale =
        FlightTuning::HUD::SpeedScale
        * uiScale;

    const float digitSpacing =
        FlightTuning::HUD::DigitSpacing
        * uiScale;

    if (m_speedTexture)
    {
        spriteBatch->Draw(
            m_speedTexture.Get(),
            speedLabelPos,
            nullptr,
            Colors::White,
            0.0f,
            Vector2::Zero,
            speedScale
        );
    }

    if (m_numberTexture)
    {
        DrawNumber(
            spriteBatch,
            (m_speedKnots / 100) % 10,
            speedNumberPos,
            speedScale
        );

        DrawNumber(
            spriteBatch,
            (m_speedKnots / 10) % 10,
            speedNumberPos
            + Vector2(digitSpacing, 0.0f),
            speedScale
        );

        DrawNumber(
            spriteBatch,
            m_speedKnots % 10,
            speedNumberPos
            + Vector2(digitSpacing * 2.0f, 0.0f),
            speedScale
        );
    }
}

void GameHUD::DrawNumber(
    DirectX::SpriteBatch* spriteBatch,
    int number,
    const Vector2& position,
    float scale)
{
    if (!spriteBatch || !m_numberTexture)
    {
        return;
    }

    number = std::clamp(number, 0, 9);

    constexpr int digitWidth = 64;
    constexpr int digitHeight = 64;
    const RECT sourceRect{
        static_cast<LONG>(number * digitWidth),
        0,
        static_cast<LONG>((number + 1) * digitWidth),
        digitHeight
    };

    spriteBatch->Draw(
        m_numberTexture.Get(),
        position,
        &sourceRect,
        Colors::White,
        0.0f,
        Vector2::Zero,
        scale);
}
