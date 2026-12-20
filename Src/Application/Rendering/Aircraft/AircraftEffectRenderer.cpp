
#include "pch.h"
#include "AircraftEffectRenderer.h"

#include "../../World/GameWorld.h"
#include <algorithm>
#include <cmath>

#include "../../Config/FlightTuning.h"
#include "../../DebugTools/DebugSettings.h"

bool AircraftEffectRenderer::Initialize(
    ID3D11Device* device
)
{
    if (!device)
    {
        return false;
    }

    // =========================
    // Thruster Glow
    // =========================

    if (!m_glowEffect.Initialize(
        device,
        FlightTuning::Assets::Effects::ThrusterGlowTexture
    ))
    {
        OutputDebugStringA(
            "Aircraft Glow Initialize Failed!\n"
        );

        return false;
    }

    // =========================
    // Thruster Flame
    // =========================

    if (!m_flameEffect.Initialize(
        device,
        FlightTuning::Assets::Effects::ThrusterFlameTexture
    ))
    {
        OutputDebugStringA(
            "Aircraft Flame Initialize Failed!\n"
        );

        return false;
    }

    // =========================
    // Heat Distortion
    // =========================

    if (!m_heatDistortionEffect.Initialize(
        device,
        FlightTuning::Assets::Effects::HeatNoiseTexture
    ))
    {
        OutputDebugStringA(
            "Aircraft Heat Distortion Initialize Failed!\n"
        );

        return false;
    }

    m_heatDistortionEffect.SetScreenSize(
        FlightTuning::Screen::Width,
        FlightTuning::Screen::Height
    );

    // =========================
    // Wingtip Vapor
    // =========================

    if (!m_leftWingtipVapor.Initialize(device) ||
        !m_rightWingtipVapor.Initialize(device))
    {
        OutputDebugStringA(
            "Wingtip Vapor Initialize Failed!\n"
        );

        return false;
    }

    return true;
}

void AircraftEffectRenderer::Update(
    float dt,
    const Aircraft& aircraft
)
{
    // =========================
    // Heat Distortion
    // =========================

    m_heatDistortionEffect.Update(dt);

    // =========================
    // Wingtip Vapor
    // =========================

    if (aircraft.IsDestroyed())
    {
        m_leftWingtipVapor.Reset();
        m_rightWingtipVapor.Reset();

        m_wingtipVaporStrength = 0.0f;

        return;
    }

    const WingtipMounts mounts =
        CalculateWingtipMounts(aircraft);

    // G値から目標強度を計算
    const float targetStrength =
        CalculateWingtipVaporStrength(aircraft);

    // 発生時と停止時で追従速度を変更
    const float lambda =
        targetStrength > m_wingtipVaporStrength
        ? FlightTuning::WingtipVapor::FadeInLambda
        : FlightTuning::WingtipVapor::FadeOutLambda;

    // FPSに依存しない指数補間
    const float blend =
        1.0f - std::exp(-lambda * dt);

    m_wingtipVaporStrength +=
        (targetStrength - m_wingtipVaporStrength)
        * blend;

    // 十分に小さくなったら完全に停止
    if (targetStrength == 0.0f &&
        m_wingtipVaporStrength < 0.001f)
    {
        m_wingtipVaporStrength = 0.0f;
    }

    // 左右のベイパーを更新
    m_leftWingtipVapor.Update(
        dt,
        mounts.left,
        m_wingtipVaporStrength
    );

    m_rightWingtipVapor.Update(
        dt,
        mounts.right,
        m_wingtipVaporStrength
    );
}

AircraftEffectRenderer::ThrusterMounts
AircraftEffectRenderer::CalculateThrusterMounts(
    const Aircraft& aircraft
)
{
    using namespace DirectX::SimpleMath;

    const Vector3 forward = aircraft.GetForward();
    const Vector3 right = aircraft.GetRight();
    const Vector3 up = aircraft.GetUp();

    const Vector3 center =
        aircraft.GetPosition()
        - forward * FlightTuning::Thruster::BackOffset
        - up * FlightTuning::Thruster::VerticalOffset;

    ThrusterMounts mounts{};

    mounts.left =
        center - right * FlightTuning::Thruster::SideOffset;

    mounts.right =
        center + right * FlightTuning::Thruster::SideOffset;

    mounts.direction = -forward;

    return mounts;
}

float AircraftEffectRenderer::CalculateSpeedRatio(
    const Aircraft& aircraft
)
{
    const float minSpeed =
        FlightTuning::Aircraft::MinSpeed;

    const float maxSpeed =
        FlightTuning::Aircraft::MaxSpeed;

    return std::clamp(
        (aircraft.GetSpeed() - minSpeed)
        / (maxSpeed - minSpeed),
        0.0f,
        1.0f
    );
}

float AircraftEffectRenderer::CalculateWingtipVaporStrength(
    const Aircraft& aircraft
)
{
    using namespace FlightTuning::WingtipVapor;

    // =========================
    // G Load Factor
    // =========================

    const float gRatio = std::clamp(
        (aircraft.GetGLoad() - StartG)
        / (MaxG - StartG),
        0.0f,
        1.0f
    );

    const float gFactor =
        gRatio * gRatio
        * (3.0f - 2.0f * gRatio);

    // =========================
    // Speed Factor
    // =========================

    const float speedRatio = std::clamp(
        (aircraft.GetSpeed() - StartSpeed)
        / (MaxSpeed - StartSpeed),
        0.0f,
        1.0f
    );

    const float speedFactor =
        speedRatio * speedRatio
        * (3.0f - 2.0f * speedRatio);

    // =========================
    // Final Strength
    // =========================

    return gFactor * speedFactor;
}

AircraftEffectRenderer::WingtipMounts
AircraftEffectRenderer::CalculateWingtipMounts(
    const Aircraft& aircraft
)
{
    using namespace DirectX::SimpleMath;

    const Vector3 forward = aircraft.GetForward();
    const Vector3 right = aircraft.GetRight();
    const Vector3 up = aircraft.GetUp();

    const Vector3 center =
        aircraft.GetPosition()
        - forward * FlightTuning::WingtipVapor::BackOffset
        + up * FlightTuning::WingtipVapor::VerticalOffset;

    WingtipMounts mounts{};

    mounts.left =
        center
        - right * FlightTuning::WingtipVapor::SideOffset;

    mounts.right =
        center
        + right * FlightTuning::WingtipVapor::SideOffset;

    return mounts;
}


void AircraftEffectRenderer::DrawGlow(
    ID3D11DeviceContext* context,
    const Aircraft& aircraft,
    const DirectX::SimpleMath::Vector3& cameraPosition,
    const DirectX::SimpleMath::Matrix& view,
    const DirectX::SimpleMath::Matrix& projection,
    DirectX::CommonStates* states
)
{
    using namespace DirectX::SimpleMath;

    if (!context || !states)
    {
        return;
    }

    // =========================
    // Thruster Positions
    // =========================

    const ThrusterMounts mounts =
        CalculateThrusterMounts(aircraft);

    // =========================
    // Glow Parameters
    // =========================

    const float speedRatio =
        CalculateSpeedRatio(aircraft);

    const float glowSize =
        FlightTuning::Thruster::GlowBaseSize
        + speedRatio
        * FlightTuning::Thruster::GlowSpeedSize;

    const float alpha =
        FlightTuning::Thruster::GlowBaseAlpha
        + speedRatio
        * FlightTuning::Thruster::GlowSpeedAlpha;

    const Vector2 size(glowSize, glowSize);

    // =========================
    // Draw Left / Right
    // =========================

    m_glowEffect.Draw(
        context,
        mounts.left,
        cameraPosition,
        view,
        projection,
        size,
        alpha,
        states
    );

    m_glowEffect.Draw(
        context,
        mounts.right,
        cameraPosition,
        view,
        projection,
        size,
        alpha,
        states
    );
}

void AircraftEffectRenderer::DrawFlame(
    ID3D11DeviceContext* context,
    const Aircraft& aircraft,
    const DirectX::SimpleMath::Vector3& cameraPosition,
    const DirectX::SimpleMath::Matrix& view,
    const DirectX::SimpleMath::Matrix& projection,
    DirectX::CommonStates* states
)
{
    using namespace DirectX::SimpleMath;

    if (!context || !states)
    {
        return;
    }

    const ThrusterMounts mounts =
        CalculateThrusterMounts(aircraft);

    const float speedRatio =
        CalculateSpeedRatio(aircraft);

    // =========================
    // Flame Parameters
    // =========================

    const float flameWidth =
        FlightTuning::Thruster::FlameBaseWidth
        + speedRatio
        * FlightTuning::Thruster::FlamePowerWidth;

    const float flameLength =
        FlightTuning::Thruster::FlameBaseLength
        + speedRatio
        * FlightTuning::Thruster::FlamePowerLength;

    const float flameAlpha =
        FlightTuning::Thruster::FlameBaseAlpha
        + speedRatio
        * FlightTuning::Thruster::FlamePowerAlpha;

    const Vector2 flameSize(
        flameWidth,
        flameLength
    );

    // =========================
    // Flame Positions
    // =========================

    const Vector3 flameOffset =
        mounts.direction
        * flameLength
        * FlightTuning::Thruster::FlamePositionOffset;

    const Vector3 leftFlamePos =
        mounts.left + flameOffset;

    const Vector3 rightFlamePos =
        mounts.right + flameOffset;

    // =========================
    // Draw
    // =========================

    m_flameEffect.DrawDirectional(
        context,
        leftFlamePos,
        mounts.direction,
        cameraPosition,
        view,
        projection,
        flameSize,
        flameAlpha,
        states
    );

    m_flameEffect.DrawDirectional(
        context,
        rightFlamePos,
        mounts.direction,
        cameraPosition,
        view,
        projection,
        flameSize,
        flameAlpha,
        states
    );
}


void AircraftEffectRenderer::DrawHeatDistortion(
    ID3D11DeviceContext* context,
    ID3D11ShaderResourceView* sceneTexture,
    const Aircraft& aircraft,
    const DirectX::SimpleMath::Vector3& cameraPosition,
    const DirectX::SimpleMath::Matrix& view,
    const DirectX::SimpleMath::Matrix& projection,
    DirectX::CommonStates* states
)
{
    using namespace DirectX::SimpleMath;

    if (!context || !sceneTexture || !states)
    {
        return;
    }

    // =========================
    // Aircraft / Thruster
    // =========================

    const ThrusterMounts mounts =
        CalculateThrusterMounts(aircraft);

    const float speedRatio =
        CalculateSpeedRatio(aircraft);

    // HeatDistortionのノイズ流速を設定
    m_heatDistortionEffect.SetFlowSpeedRatio(
        speedRatio
    );

    // =========================
    // Heat Distortion Parameters
    // =========================

    const float strength =
        FlightTuning::HeatDistortion::BaseStrength
        + speedRatio
        * FlightTuning::HeatDistortion::PowerStrength;

    const float heatWidth =
        FlightTuning::HeatDistortion::BaseWidth
        + speedRatio
        * FlightTuning::HeatDistortion::PowerWidth;

    const float heatLength =
        FlightTuning::HeatDistortion::BaseLength
        + speedRatio
        * FlightTuning::HeatDistortion::PowerLength;

    const Vector2 heatSize(
        heatWidth,
        heatLength
    );


    // =========================
    // Heat Distortion Position Adjustment
    // =========================

    // + 後方 / - 前方
    constexpr float rearAdjust = -0.4f;

    // + 上 / - 下
    constexpr float verticalAdjust = 0.0f;

    // + 右 / - 左
    constexpr float lateralAdjust = 0.0f;

    const Vector3 heatOffset =
        mounts.direction *
        (
            heatLength *
            FlightTuning::HeatDistortion::PositionOffset
            + rearAdjust
            )
        + aircraft.GetUp() * verticalAdjust
        + aircraft.GetRight() * lateralAdjust;

    const Vector3 leftHeatPos =
        mounts.left + heatOffset;

    const Vector3 rightHeatPos =
        mounts.right + heatOffset;


    // =========================
    // Nozzle Heat Distortion
    // =========================

    // 噴射口周辺の円形熱歪み
    const float nozzleSize =
        0.36f + speedRatio * 0.16f;

    const Vector2 nozzleHeatSize(
        nozzleSize,
        nozzleSize
    );

    // 後方へ伸びる熱波より弱め
    const float nozzleStrength =
        0.0012f + speedRatio * 0.0022f;

    // Glowより少し後ろに配置
    const Vector3 nozzleOffset =
        mounts.direction * 0.30f;

    // 左エンジン
    m_heatDistortionEffect.DrawBillboard(
        context,
        sceneTexture,
        mounts.left + nozzleOffset,
        cameraPosition,
        view,
        projection,
        nozzleHeatSize,
        nozzleStrength,
        states
    );

    // 右エンジン
    m_heatDistortionEffect.DrawBillboard(
        context,
        sceneTexture,
        mounts.right + nozzleOffset,
        cameraPosition,
        view,
        projection,
        nozzleHeatSize,
        nozzleStrength,
        states
    );


    // =========================
    // Draw Left
    // =========================

    m_heatDistortionEffect.Draw(
        context,
        sceneTexture,
        leftHeatPos,
        mounts.direction,
        cameraPosition,
        view,
        projection,
        heatSize,
        strength,
        states
    );

    // =========================
    // Draw Right
    // =========================

    m_heatDistortionEffect.Draw(
        context,
        sceneTexture,
        rightHeatPos,
        mounts.direction,
        cameraPosition,
        view,
        projection,
        heatSize,
        strength,
        states
    );
}

void AircraftEffectRenderer::DrawWingtipVapor(
    ID3D11DeviceContext* context,
    const DirectX::SimpleMath::Vector3& cameraPosition,
    const DirectX::SimpleMath::Matrix& view,
    const DirectX::SimpleMath::Matrix& projection,
    DirectX::CommonStates* states
)
{
    if (!DebugSettings::Graphics::WingtipVapor)
    {
        return;
    }

    if (!context || !states)
    {
        return;
    }

    // =========================
    // Visibility Check
    // =========================

    const bool drawLeft =
        m_leftWingtipVapor.HasVisibleTrail();

    const bool drawRight =
        m_rightWingtipVapor.HasVisibleTrail();

    if (!drawLeft && !drawRight)
    {
        return;
    }

    // =========================
    // Save Render States
    // =========================

    Microsoft::WRL::ComPtr<ID3D11BlendState> oldBlend;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> oldDepth;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> oldRaster;

    float oldBlendFactor[4]{};

    UINT oldSampleMask = 0;
    UINT oldStencilRef = 0;

    context->OMGetBlendState(
        oldBlend.GetAddressOf(),
        oldBlendFactor,
        &oldSampleMask
    );

    context->OMGetDepthStencilState(
        oldDepth.GetAddressOf(),
        &oldStencilRef
    );

    context->RSGetState(
        oldRaster.GetAddressOf()
    );

    // =========================
    // Vapor Render States
    // =========================

    context->OMSetBlendState(
        states->NonPremultiplied(),
        nullptr,
        0xFFFFFFFF
    );

    context->OMSetDepthStencilState(
        states->DepthRead(),
        0
    );

    context->RSSetState(
        states->CullNone()
    );

    // =========================
    // Left / Right Vapor
    // =========================

    if (drawLeft)
    {
        m_leftWingtipVapor.Draw(
            context,
            cameraPosition,
            view,
            projection
        );
    }

    if (drawRight)
    {
        m_rightWingtipVapor.Draw(
            context,
            cameraPosition,
            view,
            projection
        );
    }

    // =========================
    // Restore Render States
    // =========================

    context->OMSetBlendState(
        oldBlend.Get(),
        oldBlendFactor,
        oldSampleMask
    );

    context->OMSetDepthStencilState(
        oldDepth.Get(),
        oldStencilRef
    );

    context->RSSetState(
        oldRaster.Get()
    );
}