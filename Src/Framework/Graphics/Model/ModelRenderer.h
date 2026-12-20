#pragma once

#include <d3d11.h>
#include <wrl/client.h>

#include <SimpleMath.h>

#include "Model.h"

class ShadowMap;

struct MatrixBuffer
{
    DirectX::SimpleMath::Matrix world;
    DirectX::SimpleMath::Matrix view;
    DirectX::SimpleMath::Matrix projection;
};


struct MaterialBuffer
{
    DirectX::XMFLOAT4 diffuseColor;

    int useTexture;
    int useLighting;
    float brightness;
    float metallic;

    float roughness;
    int terrainMode;

    // Terrain Rock Texture
    int useTerrainRockTexture;
    float terrainRockScale;

    // Terrain Appearance
    DirectX::XMFLOAT4 terrainGroundColor;
    DirectX::XMFLOAT4 terrainRockColor;

    // Terrain Ground Texture
    int useTerrainGroundTexture;
    float terrainGroundScale;
    float terrainPadding[2];
};


struct LightBuffer
{
    DirectX::XMFLOAT3 lightDirection;
    float lightIntensity;

    DirectX::XMFLOAT3 lightColor;
    float ambientStrength;
};

struct CameraBuffer
{
    DirectX::XMFLOAT3 cameraPosition;
    float aerialPerspectiveStrength;

    // x : Viewport TopLeftX
    // y : Viewport TopLeftY
    // z : Viewport Width
    // w : Viewport Height
    DirectX::XMFLOAT4 aerialPerspectiveViewport;

    // x : World Unit (km)
    // y : Maximum Distance (km)
    // z : LUT Depth
    // w : LUT Ready
    DirectX::XMFLOAT4 aerialPerspectiveParameters;

    // xyz : Sun Direction
    // w   : Sky View LUT Ready
    DirectX::XMFLOAT4 skyViewSceneParameters;

    // x : Reference Level
    // y : Bottom Radius Km
    // z : Sky View LUT Width
    // w : Sky View LUT Height
    DirectX::XMFLOAT4 skyViewMappingParameters;
};

static_assert(sizeof(CameraBuffer) == 80);

struct TerrainMotionBuffer
{
    DirectX::SimpleMath::Matrix
        currentViewProjection;

    DirectX::SimpleMath::Matrix
        previousViewProjection;

    int debugEnabled = 0;
    float padding[3] = {};
};

struct alignas(16) ShadowFilterSettings
{
    // Bias Multipliers
    float modelNormalBiasMultiplier = 1.0f;
    float modelReceiverBiasMultiplier = 1.0f;
    float terrainNormalBiasMultiplier = 1.0f;
    float terrainReceiverBiasMultiplier = 1.0f;

    // PCF Radius
    float modelPCFRadius = 1.0f;
    float terrainPCFRadii[3] =
    {
        1.0f,
        1.0f,
        1.0f
    };
};

static_assert(sizeof(ShadowFilterSettings) == 32);

struct alignas(16) ShadowBuffer
{
    static constexpr UINT MaxCascades = 3;

    DirectX::SimpleMath::Matrix
        lightViewProjection[MaxCascades];

    float cascadeFarDepths[4] = {};
    float cascadeNormalBiases[4] = {};
    float cascadeBlendStarts[4] = {};

    float receiverBias = 0.0f;
    int shadowEnabled = 0;
    int cascadeCount = 0;
    int debugMode = 0;

    // Shadow Distance Fade
    float distanceFadeStart = 0.0f;
    float distanceFadeEnd = 0.0f;
    float padding[2] = {};

    // Shadow Filter Settings
    ShadowFilterSettings filterSettings{};
};

static_assert(sizeof(ShadowBuffer) == 304);

class ModelRenderer
{
public:
    ModelRenderer() = default;
    ~ModelRenderer() = default;

    bool Initialize(ID3D11Device* device);

    void Draw(
        ID3D11DeviceContext* context,
        const Model& model,
        const DirectX::SimpleMath::Matrix& world,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        ID3D11SamplerState* sampler,
        float brightness = 1.0f,
        bool useLighting = true,
        bool terrainMode = false,
        ID3D11ShaderResourceView* terrainRockTexture = nullptr,
        float terrainRockScale = 0.08f,
        ID3D11ShaderResourceView* terrainGroundTexture = nullptr,
        float terrainGroundScale = 0.02f
    );

    void DrawDepth(
        ID3D11DeviceContext* context,
        const Model& model,
        const DirectX::SimpleMath::Matrix& world,
        const DirectX::SimpleMath::Matrix& lightView,
        const DirectX::SimpleMath::Matrix& lightProjection
    );


    void SetLight(
        const DirectX::XMFLOAT3& direction,
        float intensity,
        const DirectX::XMFLOAT3& color,
        float ambientStrength
    )
    {
        m_lightDirection =
            direction;

        m_lightIntensity =
            intensity;

        m_lightColor =
            color;

        m_ambientStrength =
            ambientStrength;
    }

    void SetCameraPosition(
        const DirectX::XMFLOAT3& position
    )
    {
        m_cameraPosition =
            position;
    }

    // ==========================
    // Aerial Perspective Parameters
    // ==========================

    void SetAerialPerspectiveParameters(
        const D3D11_VIEWPORT& viewport,
        float worldUnitKm,
        float maxDistanceKm,
        float lutDepth,
        float strength,
        bool ready
    )
    {
        m_aerialPerspectiveViewport =
            DirectX::XMFLOAT4(
                viewport.TopLeftX,
                viewport.TopLeftY,
                viewport.Width,
                viewport.Height
            );

        m_aerialPerspectiveParameters =
            DirectX::XMFLOAT4(
                worldUnitKm,
                maxDistanceKm,
                lutDepth,
                ready ? 1.0f : 0.0f
            );

        m_aerialPerspectiveStrength =
            strength;
    }

    // ==========================
    // Sky View Scene Parameters
    // ==========================

    void SetSkyViewSceneParameters(
        const DirectX::XMFLOAT3& sunDirection,
        bool ready,
        float referenceLevel,
        float bottomRadiusKm,
        float lutWidth,
        float lutHeight
    )
    {
        m_skyViewSceneParameters =
            DirectX::XMFLOAT4(
                sunDirection.x,
                sunDirection.y,
                sunDirection.z,
                ready ? 1.0f : 0.0f
            );

        m_skyViewMappingParameters =
            DirectX::XMFLOAT4(
                referenceLevel,
                bottomRadiusKm,
                lutWidth,
                lutHeight
            );
    }

    void DisableAerialPerspective()
    {
        m_aerialPerspectiveParameters.w = 0.0f;

        m_skyViewSceneParameters.w = 0.0f;
    }

    void SetTerrainColors(
        const DirectX::XMFLOAT4& groundColor,
        const DirectX::XMFLOAT4& rockColor
    )
    {
        m_terrainGroundColor = groundColor;
        m_terrainRockColor = rockColor;
    }

    void SetShadowMap(
        const ShadowMap* shadowMap,
        float receiverBias = 0.0f,
        int debugMode = 0,
        float normalBiasScale = 0.5f,
        float distanceFadeRatio = 0.0f,
        const ShadowFilterSettings& filterSettings =
        ShadowFilterSettings{}
    )
    {
        m_shadowMap = shadowMap;
        m_shadowReceiverBias = receiverBias;
        m_shadowDebugMode = debugMode;
        m_shadowNormalBiasScale = normalBiasScale;
        m_shadowDistanceFadeRatio = distanceFadeRatio;

        m_shadowFilterSettings = filterSettings;
    }

    void SetTerrainMotionDebug(
        const DirectX::SimpleMath::Matrix& current,
        const DirectX::SimpleMath::Matrix& previous
    )
    {
        m_terrainMotionData.currentViewProjection =
            current.Transpose();

        m_terrainMotionData.previousViewProjection =
            previous.Transpose();

        m_terrainMotionData.debugEnabled = 1;
    }

    void DisableTerrainMotionDebug()
    {
        m_terrainMotionData.debugEnabled = 0;
    }

    void SetTerrainMotionRTV(
        ID3D11RenderTargetView* rtv
    )
    {
        m_terrainMotionRTV = rtv;
    }

    ID3D11Buffer* GetMatrixBuffer() const
    {
        return m_matrixBuffer.Get();
    }

    ID3D11Buffer* GetMaterialBuffer() const
    {
        return m_materialBuffer.Get();
    }

private:
    Microsoft::WRL::ComPtr<ID3D11VertexShader>
        m_vertexShader;

    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_pixelShader;

    Microsoft::WRL::ComPtr<ID3D11InputLayout>
        m_inputLayout;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_matrixBuffer;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_materialBuffer;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_lightBuffer;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_cameraBuffer;

    DirectX::XMFLOAT3 m_lightDirection =
    {
        0.5f,
        -1.0f,
        0.5f
    };

    float m_lightIntensity =
        0.7f;

    DirectX::XMFLOAT3 m_lightColor =
    {
        1.0f,
        1.0f,
        1.0f
    };

    float m_ambientStrength =
        0.3f;

    DirectX::XMFLOAT3 m_cameraPosition =
    {
        0.0f,
        0.0f,
        0.0f
    };

    // ==========================
    // Aerial Perspective
    // ==========================

    DirectX::XMFLOAT4 m_aerialPerspectiveViewport =
    {
        0.0f,
        0.0f,
        1.0f,
        1.0f
    };

    DirectX::XMFLOAT4 m_aerialPerspectiveParameters =
    {
        0.0f,
        0.0f,
        0.0f,
        0.0f
    };

    float m_aerialPerspectiveStrength = 0.0f;

    DirectX::XMFLOAT4 m_skyViewSceneParameters =
    {
        0.0f,
        1.0f,
        0.0f,
        0.0f
    };

    DirectX::XMFLOAT4 m_skyViewMappingParameters =
    {
        0.0f,
        0.0f,
        0.0f,
        0.0f
    };

    // =========================
    // Terrain Appearance
    // =========================

    DirectX::XMFLOAT4 m_terrainGroundColor{
        0.22f, 0.34f, 0.18f, 1.0f
    };

    DirectX::XMFLOAT4 m_terrainRockColor{
        0.42f, 0.40f, 0.36f, 1.0f
    };

    // Terrain Motion Vector
    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_terrainMotionBuffer;

    TerrainMotionBuffer m_terrainMotionData{};

    // Terrain Motion Render Target
    ID3D11RenderTargetView*
        m_terrainMotionRTV = nullptr;

    // =========================
    // Shadow Depth Resources
    // =========================

    Microsoft::WRL::ComPtr<ID3D11VertexShader>
        m_shadowDepthVS;

    Microsoft::WRL::ComPtr<ID3D11InputLayout>
        m_shadowDepthInputLayout;

    // =========================
    // Shadow Mapping
    // =========================

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_shadowBuffer;

    Microsoft::WRL::ComPtr<ID3D11SamplerState>
        m_fallbackShadowSampler;

    // GameSceneÇ™èäóLÇ∑ÇÈShadowMapÇéQè∆
    const ShadowMap* m_shadowMap = nullptr;

    float m_shadowReceiverBias = 0.0f;

    int m_shadowDebugMode = 0;

    float m_shadowNormalBiasScale = 0.5f;

    float m_shadowDistanceFadeRatio = 0.0f;

    ShadowFilterSettings m_shadowFilterSettings{};
};