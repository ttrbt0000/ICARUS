
#pragma once

#include <d3d11.h>

#include "../../Effects/ThrusterEffect/ThrusterEffect.h"
#include "../../Effects/HeatDistortionEffect/HeatDistortionEffect.h"
#include "../../Effects/WingtipVaporEffect/WingtipVaporEffect.h"

class Aircraft;
class AircraftEffectRenderer
{
public:
    AircraftEffectRenderer() = default;
    ~AircraftEffectRenderer() = default;

    bool Initialize(ID3D11Device* device);

    void Update(
        float dt,
        const Aircraft& aircraft
    );
    void DrawHeatDistortion(
        ID3D11DeviceContext* context,
        ID3D11ShaderResourceView* sceneTexture,
        const Aircraft& aircraft,
        const DirectX::SimpleMath::Vector3& cameraPosition,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        DirectX::CommonStates* states
    );


    void DrawGlow(
        ID3D11DeviceContext* context,
        const Aircraft& aircraft,
        const DirectX::SimpleMath::Vector3& cameraPosition,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        DirectX::CommonStates* states
    );


    void DrawFlame(
        ID3D11DeviceContext* context,
        const Aircraft& aircraft,
        const DirectX::SimpleMath::Vector3& cameraPosition,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        DirectX::CommonStates* states
    );

    void DrawWingtipVapor(
        ID3D11DeviceContext* context,
        const DirectX::SimpleMath::Vector3& cameraPosition,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        DirectX::CommonStates* states
    );

private:
    // スラスターグロー
    ThrusterEffect m_glowEffect;

    // 排気炎
    ThrusterEffect m_flameEffect;

    // 熱歪み
    HeatDistortionEffect m_heatDistortionEffect;

    // 翼端ベイパー
    WingtipVaporEffect m_leftWingtipVapor;
    WingtipVaporEffect m_rightWingtipVapor;

    float m_wingtipVaporStrength = 0.0f;
    
    struct ThrusterMounts
    {
        DirectX::SimpleMath::Vector3 left;
        DirectX::SimpleMath::Vector3 right;
        DirectX::SimpleMath::Vector3 direction;
    };

    static ThrusterMounts CalculateThrusterMounts(
        const Aircraft& aircraft
    );

    static float CalculateSpeedRatio(
        const Aircraft& aircraft
    );

    static float CalculateWingtipVaporStrength(
        const Aircraft& aircraft
    );

    struct WingtipMounts
    {
        DirectX::SimpleMath::Vector3 left;
        DirectX::SimpleMath::Vector3 right;
    };

    static WingtipMounts CalculateWingtipMounts(
        const Aircraft& aircraft
    );
};
