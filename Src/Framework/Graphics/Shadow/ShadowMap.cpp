#include "pch.h"
#include "ShadowMap.h"

#include <cmath>
#include <algorithm>
#include <cstdio>

bool ShadowMap::Initialize(
    ID3D11Device* device,
    UINT resolution,
    UINT cascadeCount,
    INT depthBias,
    float slopeScaledDepthBias,
    float depthBiasClamp
)
{
    if (!device ||
        resolution == 0 ||
        cascadeCount == 0)
    {
        return false;
    }

    // =========================
    // Depth Texture
    // =========================

    D3D11_TEXTURE2D_DESC textureDesc{};

    textureDesc.Width = resolution;
    textureDesc.Height = resolution;

    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = cascadeCount;

    textureDesc.Format =
        DXGI_FORMAT_R32_TYPELESS;

    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;

    textureDesc.Usage =
        D3D11_USAGE_DEFAULT;

    textureDesc.BindFlags =
        D3D11_BIND_DEPTH_STENCIL |
        D3D11_BIND_SHADER_RESOURCE;

    HRESULT hr = device->CreateTexture2D(
        &textureDesc,
        nullptr,
        m_depthTexture.ReleaseAndGetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[ShadowMap] Depth Texture Create Failed!\n"
        );

        return false;
    }

    // =========================
    // Cascade Depth Stencil Views
    // =========================

    m_depthStencilViews.clear();
    m_depthStencilViews.resize(cascadeCount);

    for (UINT i = 0; i < cascadeCount; ++i)
    {
        D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};

        dsvDesc.Format =
            DXGI_FORMAT_D32_FLOAT;

        dsvDesc.ViewDimension =
            D3D11_DSV_DIMENSION_TEXTURE2DARRAY;

        dsvDesc.Texture2DArray.MipSlice = 0;

        dsvDesc.Texture2DArray.FirstArraySlice = i;

        dsvDesc.Texture2DArray.ArraySize = 1;

        hr = device->CreateDepthStencilView(
            m_depthTexture.Get(),
            &dsvDesc,
            m_depthStencilViews[i].GetAddressOf()
        );

        if (FAILED(hr))
        {
            OutputDebugStringA(
                "[ShadowMap] Cascade DSV Create Failed!\n"
            );

            return false;
        }

        OutputDebugStringA(
            "[ShadowMap] Cascade DSV Create Success!\n"
        );
    }

    // =========================
    // Cascade Shader Resource View
    // =========================

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};

    srvDesc.Format =
        DXGI_FORMAT_R32_FLOAT;

    srvDesc.ViewDimension =
        D3D11_SRV_DIMENSION_TEXTURE2DARRAY;

    srvDesc.Texture2DArray.MostDetailedMip = 0;

    srvDesc.Texture2DArray.MipLevels = 1;

    srvDesc.Texture2DArray.FirstArraySlice = 0;

    srvDesc.Texture2DArray.ArraySize = cascadeCount;

    hr = device->CreateShaderResourceView(
        m_depthTexture.Get(),
        &srvDesc,
        m_shaderResourceView.ReleaseAndGetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[ShadowMap] Array SRV Create Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "[ShadowMap] Array SRV Create Success!\n"
    );

    // =========================
    // Comparison Sampler
    // =========================

    D3D11_SAMPLER_DESC samplerDesc{};

    samplerDesc.Filter =
        D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;

    samplerDesc.AddressU =
        D3D11_TEXTURE_ADDRESS_BORDER;

    samplerDesc.AddressV =
        D3D11_TEXTURE_ADDRESS_BORDER;

    samplerDesc.AddressW =
        D3D11_TEXTURE_ADDRESS_BORDER;

    samplerDesc.ComparisonFunc =
        D3D11_COMPARISON_LESS_EQUAL;

    samplerDesc.MaxAnisotropy = 1;

    samplerDesc.BorderColor[0] = 1.0f;
    samplerDesc.BorderColor[1] = 1.0f;
    samplerDesc.BorderColor[2] = 1.0f;
    samplerDesc.BorderColor[3] = 1.0f;

    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = 0.0f;

    hr = device->CreateSamplerState(
        &samplerDesc,
        m_comparisonSampler.ReleaseAndGetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[ShadowMap] Sampler Create Failed!\n"
        );

        return false;
    }

    // =========================
    // Shadow Rasterizer State
    // =========================

    D3D11_RASTERIZER_DESC rasterizerDesc{};

    rasterizerDesc.FillMode =
        D3D11_FILL_SOLID;

    rasterizerDesc.CullMode =
        D3D11_CULL_NONE;

    rasterizerDesc.FrontCounterClockwise =
        FALSE;

    // Depth Bias
    rasterizerDesc.DepthBias =
        depthBias;

    rasterizerDesc.SlopeScaledDepthBias =
        slopeScaledDepthBias;

    rasterizerDesc.DepthBiasClamp =
        depthBiasClamp;

    // Rasterizer Settings
    rasterizerDesc.DepthClipEnable =
        TRUE;

    rasterizerDesc.ScissorEnable =
        FALSE;

    rasterizerDesc.MultisampleEnable =
        FALSE;

    rasterizerDesc.AntialiasedLineEnable =
        FALSE;

    hr = device->CreateRasterizerState(
        &rasterizerDesc,
        m_rasterizerState.ReleaseAndGetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[ShadowMap] Rasterizer State Create Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "[ShadowMap] Rasterizer State Create Success!\n"
    );

    // =========================
    // Viewport
    // =========================

    m_viewport.TopLeftX = 0.0f;
    m_viewport.TopLeftY = 0.0f;

    m_viewport.Width =
        static_cast<float>(resolution);

    m_viewport.Height =
        static_cast<float>(resolution);

    m_viewport.MinDepth = 0.0f;
    m_viewport.MaxDepth = 1.0f;

    m_resolution = resolution;

    OutputDebugStringA(
        "[ShadowMap] Initialize Success!\n"
    );

    // =========================
    // Cascade Frustum Initialize
    // =========================

    m_cascadeFrusta.clear();
    m_cascadeFrusta.resize(cascadeCount);

    m_hasCascadeFrusta = false;

    // =========================
    // Cascade Light Matrices Initialize
    // =========================

    m_cascadeLightMatrices.clear();

    m_cascadeLightMatrices.resize(cascadeCount);

    m_hasCascadeLightMatrices = false;

    return true;
}

bool ShadowMap::UpdateCascadeFrusta(
    const DirectX::SimpleMath::Matrix& cameraView,
    const DirectX::SimpleMath::Matrix& cameraProjection,
    const float* splitRatios,
    UINT splitCount,
    float maxShadowDistance,
    float blendRatio
)
{
    using namespace DirectX::SimpleMath;

    m_hasCascadeFrusta = false;
    m_hasCascadeLightMatrices = false;

    if (!splitRatios ||
        splitCount == 0 ||
        splitCount != GetCascadeCount() ||
        splitCount != m_cascadeFrusta.size() ||
        maxShadowDistance <= 0.0f || 
        !std::isfinite(blendRatio) ||
        blendRatio < 0.0f ||
        blendRatio > 0.5f)
    {

        return false;
    }

    // =========================
    // Inverse Matrices
    // =========================

    const Matrix inverseView =
        cameraView.Invert();

    const Matrix inverseProjection =
        cameraProjection.Invert();

    // =========================
    // NDC Corners
    // =========================

    const Vector2 ndcCorners[4] =
    {
        Vector2(-1.0f,  1.0f),
        Vector2(1.0f,  1.0f),
        Vector2(-1.0f, -1.0f),
        Vector2(1.0f, -1.0f)
    };

    std::array<Vector3, 4> viewNearCorners{};
    std::array<Vector3, 4> viewFarCorners{};

    // NDCからカメラ空間へ変換
    for (UINT i = 0; i < 4; ++i)
    {
        viewNearCorners[i] =
            Vector3::Transform(
                Vector3(
                    ndcCorners[i].x,
                    ndcCorners[i].y,
                    0.0f
                ),
                inverseProjection
            );

        viewFarCorners[i] =
            Vector3::Transform(
                Vector3(
                    ndcCorners[i].x,
                    ndcCorners[i].y,
                    1.0f
                ),
                inverseProjection
            );
    }

    // =========================
    // Camera Depth Range
    // =========================

    // カメラの座標系に依存せず正の深度を取得
    const float cameraNear =
        std::abs(viewNearCorners[0].z);

    const float cameraFar =
        std::abs(viewFarCorners[0].z);

    if (!std::isfinite(cameraNear) ||
        !std::isfinite(cameraFar) ||
        cameraNear <= 0.0f ||
        cameraFar <= cameraNear)
    {

        return false;
    }

    const float shadowFar =
        (std::min)(
            cameraFar,
            maxShadowDistance
            );

    if (shadowFar <= cameraNear)
    {

        return false;
    }

    const float cameraDepthRange =
        cameraFar - cameraNear;

    const float shadowDepthRange =
        shadowFar - cameraNear;

    // =========================
    // Cascade Split
    // =========================

    float previousDepth = cameraNear;
    float previousRatio = 0.0f;

    for (UINT cascade = 0;
        cascade < splitCount;
        ++cascade)
    {
        const float ratio =
            splitRatios[cascade];

        if (!std::isfinite(ratio) ||
            ratio <= previousRatio ||
            ratio > 1.0f)
        {
            return false;
        }

        CascadeFrustum& frustum =
            m_cascadeFrusta[cascade];

        frustum.nearDepth =
            previousDepth;

        frustum.farDepth =
            cameraNear
            + shadowDepthRange * ratio;

        // Cascade Blend Range
        const float cascadeDepthRange =
            frustum.farDepth - frustum.nearDepth;

        frustum.blendStartDepth =
            frustum.farDepth;

        if (cascade + 1 < splitCount)
        {
            frustum.blendStartDepth =
                frustum.farDepth
                - cascadeDepthRange * blendRatio;
        }

        // 前のカスケードのブレンド範囲まで
        // 今回の視錐台を拡張する
        float coverageNearDepth =
            frustum.nearDepth;

        if (cascade > 0)
        {
            coverageNearDepth =
                m_cascadeFrusta[cascade - 1]
                .blendStartDepth;
        }

        // カメラの視錐台全体に対する位置
        const float nearRatio =
            (coverageNearDepth - cameraNear)
            / cameraDepthRange;

        const float farRatio =
            (frustum.farDepth - cameraNear)
            / cameraDepthRange;

        // =========================
        // Cascade Frustum Corners
        // =========================

        for (UINT i = 0; i < 4; ++i)
        {
            const Vector3 edge =
                viewFarCorners[i]
                - viewNearCorners[i];

            const Vector3 cascadeNear =
                viewNearCorners[i]
                + edge * nearRatio;

            const Vector3 cascadeFar =
                viewNearCorners[i]
                + edge * farRatio;

            // カメラ空間からワールド空間へ
            frustum.corners[i] =
                Vector3::Transform(
                    cascadeNear,
                    inverseView
                );

            frustum.corners[i + 4] =
                Vector3::Transform(
                    cascadeFar,
                    inverseView
                );
        }

        previousDepth = frustum.farDepth;
        previousRatio = ratio;
    }

    m_hasCascadeFrusta = true;

    return true;
}

bool ShadowMap::UpdateCascadeLightMatrices(
    const DirectX::SimpleMath::Vector3& lightDirection,
    float casterDepthPadding
)
{
    using namespace DirectX::SimpleMath;

    m_hasCascadeLightMatrices = false;

    if (!m_hasCascadeFrusta ||
        m_resolution <= 4 ||
        m_cascadeFrusta.size() !=
        m_cascadeLightMatrices.size() ||
        lightDirection.LengthSquared() < 0.000001f ||
        casterDepthPadding < 0.0f)
    {
        return false;
    }

    // =========================
    // Light Direction
    // =========================

    Vector3 direction = lightDirection;
    direction.Normalize();

    Vector3 up = Vector3::Up;

    if (std::abs(direction.Dot(up)) > 0.99f)
    {
        up = Vector3::Right;
    }

    // =========================
    // Light Space Basis
    // =========================

    Vector3 lightRight =
        direction.Cross(up);

    lightRight.Normalize();

    Vector3 lightUp =
        lightRight.Cross(direction);

    lightUp.Normalize();

    // =========================
    // Update Each Cascade
    // =========================

    for (UINT cascade = 0;
        cascade < GetCascadeCount();
        ++cascade)
    {
        const CascadeFrustum& frustum =
            m_cascadeFrusta[cascade];

        CascadeLightMatrices& matrices =
            m_cascadeLightMatrices[cascade];

        // =========================
        // Bounding Sphere Center
        // =========================

        Vector3 center = Vector3::Zero;

        for (const auto& corner : frustum.corners)
        {
            center += corner;
        }

        center /= 8.0f;

        // =========================
        // Bounding Sphere Radius
        // =========================

        float radius = 0.0f;

        for (const auto& corner : frustum.corners)
        {
            const float distance =
                (corner - center).Length();

            radius = (std::max)(
                radius,
                distance
                );
        }

        if (!std::isfinite(radius) ||
            radius <= 0.0001f)
        {
            return false;
        }

        // =========================
        // Projection Padding
        // =========================

        // Texel Snappingやフィルタリング用の余裕
        const float resolution =
            static_cast<float>(m_resolution);

        radius *= resolution
            / (resolution - 4.0f);

        // 半径の微小な変動を抑える
        radius =
            std::ceil(radius * 16.0f)
            / 16.0f;

        matrices.projectionSize =
            radius * 2.0f;

        matrices.texelWorldSize =
            matrices.projectionSize
            / resolution;

        // =========================
        // Texel Snapping
        // =========================

        const float centerX =
            center.Dot(lightRight);

        const float centerY =
            center.Dot(lightUp);

        const float texelSize =
            matrices.texelWorldSize;

        const float snappedX =
            std::round(centerX / texelSize)
            * texelSize;

        const float snappedY =
            std::round(centerY / texelSize)
            * texelSize;

        const Vector3 snappedCenter =
            center
            + lightRight * (snappedX - centerX)
            + lightUp * (snappedY - centerY);

        // =========================
        // Light Depth Range
        // =========================

        matrices.nearClip = 1.0f;

        const float lightDistance =
            radius
            + casterDepthPadding
            + matrices.nearClip;

        matrices.farClip =
            lightDistance
            + radius
            + 1.0f;

        // =========================
        // Light Position
        // =========================

        const Vector3 lightPosition =
            snappedCenter
            - direction * lightDistance;

        // =========================
        // Light View Matrix
        // =========================

        matrices.view =
            Matrix::CreateLookAt(
                lightPosition,
                snappedCenter,
                lightUp
            );

        // =========================
        // Light Projection Matrix
        // =========================

        matrices.projection =
            Matrix::CreateOrthographic(
                matrices.projectionSize,
                matrices.projectionSize,
                matrices.nearClip,
                matrices.farClip
            );

        // =========================
        // Light View Projection
        // =========================

        matrices.viewProjection =
            matrices.view
            * matrices.projection;
    }

    m_hasCascadeLightMatrices = true;

    return true;
}

// =========================
// Initialize GPU Profiling
// =========================

bool ShadowMap::InitializeGPUProfiling(
    ID3D11Device* device,
    UINT sampleCount)
{
    if (!device)
    {
        return false;
    }

    D3D11_QUERY_DESC desc{};

    desc.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;

    if (FAILED(device->CreateQuery(
        &desc,
        m_timestampDisjointQuery.ReleaseAndGetAddressOf())))
    {
        return false;
    }

    desc.Query = D3D11_QUERY_TIMESTAMP;

    if (FAILED(device->CreateQuery(
        &desc,
        m_timestampStartQuery.ReleaseAndGetAddressOf())))
    {
        return false;
    }

    if (FAILED(device->CreateQuery(
        &desc,
        m_timestampEndQuery.ReleaseAndGetAddressOf())))
    {
        return false;
    }

    m_gpuProfilingSampleTarget =
        sampleCount > 0 ? sampleCount : 120;

    m_gpuQueryPending = false;

    m_gpuTimeSumMs = 0.0;
    m_gpuTimeMaxMs = 0.0;
    m_gpuTimeSampleCount = 0;

    OutputDebugStringA(
        "[Shadow GPU] Profiling Initialized!\n"
    );

    return true;
}

// =========================
// Begin GPU Profiling
// =========================

bool ShadowMap::BeginGPUProfiling(
    ID3D11DeviceContext* context)
{
    if (!context ||
        !m_timestampDisjointQuery.Get() ||
        !m_timestampStartQuery.Get() ||
        !m_timestampEndQuery.Get())
    {
        return false;
    }

    CollectGPUProfiling(context);

    if (m_gpuQueryPending ||
        !m_timestampDisjointQuery.Get())
    {
        return false;
    }

    context->Begin(
        m_timestampDisjointQuery.Get()
    );

    context->End(
        m_timestampStartQuery.Get()
    );

    return true;
}

// =========================
// End GPU Profiling
// =========================

void ShadowMap::EndGPUProfiling(
    ID3D11DeviceContext* context)
{
    context->End(
        m_timestampEndQuery.Get()
    );

    context->End(
        m_timestampDisjointQuery.Get()
    );

    m_gpuQueryPending = true;
}

// =========================
// Collect GPU Profiling
// =========================

void ShadowMap::CollectGPUProfiling(
    ID3D11DeviceContext* context)
{
    if (!context || !m_gpuQueryPending)
    {
        return;
    }

    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT
        disjointData{};

    UINT64 startTimestamp = 0;
    UINT64 endTimestamp = 0;

    constexpr UINT flags =
        D3D11_ASYNC_GETDATA_DONOTFLUSH;

    const HRESULT disjointResult =
        context->GetData(
            m_timestampDisjointQuery.Get(),
            &disjointData,
            sizeof(disjointData),
            flags
        );

    const HRESULT startResult =
        context->GetData(
            m_timestampStartQuery.Get(),
            &startTimestamp,
            sizeof(startTimestamp),
            flags
        );

    const HRESULT endResult =
        context->GetData(
            m_timestampEndQuery.Get(),
            &endTimestamp,
            sizeof(endTimestamp),
            flags
        );

    // 計測エラー
    if (FAILED(disjointResult) ||
        FAILED(startResult) ||
        FAILED(endResult))
    {
        OutputDebugStringA(
            "[Shadow GPU] GetData Failed!\n"
        );

        m_timestampDisjointQuery.Reset();
        m_timestampStartQuery.Reset();
        m_timestampEndQuery.Reset();

        m_gpuQueryPending = false;

        return;
    }

    // GPUの処理完了を強制的に待たない
    if (disjointResult != S_OK ||
        startResult != S_OK ||
        endResult != S_OK)
    {
        return;
    }

    m_gpuQueryPending = false;

    // 計測結果の有効性を確認
    if (disjointData.Disjoint ||
        disjointData.Frequency == 0 ||
        endTimestamp < startTimestamp)
    {
        return;
    }

    // GPU処理時間をミリ秒に変換
    const double gpuTimeMs =
        static_cast<double>(
            endTimestamp - startTimestamp
            ) /
        static_cast<double>(
            disjointData.Frequency
            ) * 1000.0;

    m_gpuTimeSumMs += gpuTimeMs;

    if (gpuTimeMs > m_gpuTimeMaxMs)
    {
        m_gpuTimeMaxMs = gpuTimeMs;
    }

    ++m_gpuTimeSampleCount;

    // 統計情報を出力
    if (m_gpuTimeSampleCount >=
        m_gpuProfilingSampleTarget)
    {
        const double averageGpuTimeMs =
            m_gpuTimeSumMs /
            static_cast<double>(
                m_gpuTimeSampleCount
                );

        char message[256]{};

        std::snprintf(
            message,
            sizeof(message),
            "[Shadow GPU] Resolution: %u / "
            "Avg: %.3f ms / "
            "Max: %.3f ms / Samples: %u\n",
            m_resolution,
            averageGpuTimeMs,
            m_gpuTimeMaxMs,
            m_gpuTimeSampleCount
        );

        OutputDebugStringA(message);

        m_gpuTimeSumMs = 0.0;
        m_gpuTimeMaxMs = 0.0;
        m_gpuTimeSampleCount = 0;
    }
}