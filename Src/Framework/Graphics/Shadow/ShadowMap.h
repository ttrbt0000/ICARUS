#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <SimpleMath.h>
#include <vector>
#include <array>

struct CascadeFrustum
{
    // カメラ空間での分割距離
    float nearDepth = 0.0f;
    float farDepth = 0.0f;

    // ブレンド開始距離
    float blendStartDepth = 0.0f;

    // ワールド空間での視錐台の8頂点
    std::array<
        DirectX::SimpleMath::Vector3,
        8
    > corners{};
};

struct CascadeLightMatrices
{
    DirectX::SimpleMath::Matrix view =
        DirectX::SimpleMath::Matrix::Identity;

    DirectX::SimpleMath::Matrix projection =
        DirectX::SimpleMath::Matrix::Identity;

    DirectX::SimpleMath::Matrix viewProjection =
        DirectX::SimpleMath::Matrix::Identity;

    // 正射影範囲
    float projectionSize = 0.0f;

    // 1テクセルあたりのワールドサイズ
    float texelWorldSize = 0.0f;

    // ライト空間の深度範囲
    float nearClip = 0.0f;
    float farClip = 0.0f;
};

class ShadowMap
{
public:
    ShadowMap() = default;
    ~ShadowMap() = default;

    bool Initialize(
        ID3D11Device* device,
        UINT resolution,
        UINT cascadeCount,
        INT depthBias,
        float slopeScaledDepthBias,
        float depthBiasClamp
    );

    // =========================
    // Cascade Frustum
    // =========================

    bool UpdateCascadeFrusta(
        const DirectX::SimpleMath::Matrix& cameraView,
        const DirectX::SimpleMath::Matrix& cameraProjection,
        const float* splitRatios,
        UINT splitCount,
        float maxShadowDistance,
        float blendRatio
    );

    // =========================
    // Cascade Light Matrices
    // =========================

    bool UpdateCascadeLightMatrices(
        const DirectX::SimpleMath::Vector3& lightDirection,
        float casterDepthPadding
    );

    const std::vector<CascadeLightMatrices>&
        GetCascadeLightMatrices() const
    {
        return m_cascadeLightMatrices;
    }

    bool HasCascadeLightMatrices() const
    {
        return m_hasCascadeLightMatrices;
    }

    const std::vector<CascadeFrustum>&
        GetCascadeFrusta() const
    {
        return m_cascadeFrusta;
    }

    bool HasCascadeFrusta() const
    {
        return m_hasCascadeFrusta;
    }

    // =========================
    // Resource Access
    // =========================

    ID3D11DepthStencilView* GetDSV(
        UINT cascadeIndex
    ) const
    {
        if (cascadeIndex >= m_depthStencilViews.size())
        {
            return nullptr;
        }

        return m_depthStencilViews[cascadeIndex].Get();
    }

    ID3D11ShaderResourceView* GetSRV() const
    {
        return m_shaderResourceView.Get();
    }

    ID3D11SamplerState* GetSampler() const
    {
        return m_comparisonSampler.Get();
    }

    const D3D11_VIEWPORT& GetViewport() const
    {
        return m_viewport;
    }

    UINT GetResolution() const
    {
        return m_resolution;
    }

    UINT GetCascadeCount() const
    {
        return static_cast<UINT>(
            m_depthStencilViews.size()
            );
    }

    ID3D11RasterizerState* GetRasterizerState() const
    {
        return m_rasterizerState.Get();
    }

    // =========================
    // GPU Profiling
    // =========================

    bool InitializeGPUProfiling(
        ID3D11Device* device,
        UINT sampleCount
    );

    bool BeginGPUProfiling(
        ID3D11DeviceContext* context
    );

    void EndGPUProfiling(
        ID3D11DeviceContext* context
    );

private:
    // =========================
    // Shadow Texture
    // =========================

    Microsoft::WRL::ComPtr<ID3D11Texture2D>
        m_depthTexture;

    std::vector<
        Microsoft::WRL::ComPtr<ID3D11DepthStencilView>
    > m_depthStencilViews;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_shaderResourceView;

    // =========================
    // Sampler
    // =========================

    Microsoft::WRL::ComPtr<ID3D11SamplerState>
        m_comparisonSampler;

    // =========================
    // Shadow Map Settings
    // =========================

    D3D11_VIEWPORT m_viewport{};

    UINT m_resolution = 0;

    // =========================
    // Shadow Rasterizer State
    // =========================

    Microsoft::WRL::ComPtr<ID3D11RasterizerState>
        m_rasterizerState;

    // =========================
    // Cascade Frusta
    // =========================

    std::vector<CascadeFrustum> m_cascadeFrusta;

    bool m_hasCascadeFrusta = false;

    // =========================
    // Cascade Light Matrices
    // =========================

    std::vector<CascadeLightMatrices>
        m_cascadeLightMatrices;

    bool m_hasCascadeLightMatrices = false;

    // =========================
    // GPU Profiling
    // =========================

    void CollectGPUProfiling(
        ID3D11DeviceContext* context
    );

    Microsoft::WRL::ComPtr<ID3D11Query>
        m_timestampDisjointQuery;

    Microsoft::WRL::ComPtr<ID3D11Query>
        m_timestampStartQuery;

    Microsoft::WRL::ComPtr<ID3D11Query>
        m_timestampEndQuery;

    bool m_gpuQueryPending = false;

    double m_gpuTimeSumMs = 0.0;
    double m_gpuTimeMaxMs = 0.0;

    UINT m_gpuTimeSampleCount = 0;
    UINT m_gpuProfilingSampleTarget = 120;
};