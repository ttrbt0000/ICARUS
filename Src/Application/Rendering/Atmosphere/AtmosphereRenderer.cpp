#include "pch.h"
#include "AtmosphereRenderer.h"
#include "../../Config/FlightTuning.h"

#include <d3dcompiler.h>
#include <cstdio>

#pragma comment(lib, "d3dcompiler.lib")

using Microsoft::WRL::ComPtr;

bool AtmosphereRenderer::Initialize(
    ID3D11Device* device
)
{
    Release();

    if (!device)
    {
        return false;
    }

    // ==========================
    // Vertex Shader
    // ==========================

    ComPtr<ID3DBlob> vsBlob;

    HRESULT hr =
        D3DReadFileToBlob(
            L"Assets/Shaders/AtmosphereVS.cso",
            vsBlob.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere] VS Load Failed!\n"
        );

        return false;
    }

    hr = device->CreateVertexShader(
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        nullptr,
        m_vertexShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere] VS Create Failed!\n"
        );

        Release();
        return false;
    }

    // ==========================
    // Pixel Shader
    // ==========================

    ComPtr<ID3DBlob> psBlob;

    hr = D3DReadFileToBlob(
        L"Assets/Shaders/AtmospherePS.cso",
        psBlob.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere] PS Load Failed!\n"
        );

        Release();
        return false;
    }

    hr = device->CreatePixelShader(
        psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr,
        m_pixelShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere] PS Create Failed!\n"
        );

        Release();
        return false;
    }

    // ==========================
    // Constant Buffer
    // ==========================

    D3D11_BUFFER_DESC bufferDesc{};

    bufferDesc.ByteWidth =
        static_cast<UINT>(
            sizeof(AtmosphereConstants)
            );

    bufferDesc.Usage =
        D3D11_USAGE_DEFAULT;

    bufferDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;

    hr = device->CreateBuffer(
        &bufferDesc,
        nullptr,
        m_constantBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere] Constant Buffer Create Failed!\n"
        );

        Release();

        return false;
    }

    // ==========================
    // Initialize GPU Profiling
    // ==========================
    
    if (FlightTuning::Atmosphere::EnableGPUProfiling)
    {
        if (!InitializeGPUProfiling(device))
        {
            OutputDebugStringA(
                "[Atmosphere GPU] Profiling Initialization Failed!\n"
            );
        }
    }

    // ==========================
    // Initialize Transmittance LUT
    // ==========================

    if (FlightTuning::Atmosphere::EnableTransmittanceLUT)
    {
        if (!InitializeTransmittanceLUT(device))
        {
            OutputDebugStringA(
                "[Atmosphere LUT] Initialization Failed!\n"
            );
        }
    }

    // ==========================
    // Initialize Multi Scattering LUT
    // ==========================

    if (FlightTuning::Atmosphere::
        EnableMultiScatteringLUT)
    {
        if (!InitializeMultiScatteringLUT(device))
        {
            OutputDebugStringA(
                "[Atmosphere LUT] Multi Scattering "
                "Initialization Failed!\n"
            );
        }
    }

    // ==========================
    // Initialize Sky View LUT
    // ==========================

    if (FlightTuning::Atmosphere::EnableSkyViewLUT)
    {
        if (!InitializeSkyViewLUT(device))
        {
            OutputDebugStringA(
                "[Atmosphere LUT] Sky View Initialization Failed!\n"
            );
        }
    }

    // ==========================
    // Initialize Aerial Perspective LUT
    // ==========================

    if (FlightTuning::Atmosphere::
        EnableAerialPerspectiveLUT)
    {
        if (!InitializeAerialPerspectiveLUT(device))
        {
            OutputDebugStringA(
                "[Atmosphere LUT] Aerial Perspective "
                "Initialization Failed!\n"
            );
        }
    }

    OutputDebugStringA(
        "[Atmosphere] Initialized!\n"
    );

    return true;
}

void AtmosphereRenderer::Draw(
    ID3D11DeviceContext* context,
    const DirectX::CommonStates* states,
    const DirectX::SimpleMath::Matrix& view,
    const DirectX::SimpleMath::Matrix& projection,
    const DirectX::SimpleMath::Vector3& cameraPosition,
    bool drawSky
)
{
    if (!context ||
        !states ||
        !IsInitialized())
    {
        return;
    }

    // ==========================
    // Collect Previous GPU Query
    // ==========================

    CollectGPUProfiling(context);

    // ==========================
    // Camera Constants
    // ==========================

    using namespace DirectX;
    using namespace DirectX::SimpleMath;

    AtmosphereConstants constants{};

    // ==========================
    // Sky View Matrix
    // ==========================

    // Remove camera translation.
    // Keep camera rotation only.
    Matrix skyView = view;

    skyView._41 = 0.0f;
    skyView._42 = 0.0f;
    skyView._43 = 0.0f;

    // ==========================
    // Inverse Sky View Projection
    // ==========================

    const Matrix skyViewProjection =
        skyView * projection;

    const Matrix inverseSkyViewProjection =
        skyViewProjection.Invert();

    constants.inverseViewProjection =
        inverseSkyViewProjection;

    constants.cameraPosition = XMFLOAT4(
        cameraPosition.x,
        cameraPosition.y,
        cameraPosition.z,
        1.0f
    );

    // ==========================
    // Atmosphere Parameters
    // ==========================

    constants.atmosphereParameters = XMFLOAT4(
        FlightTuning::Atmosphere::WorldUnitKm,
        FlightTuning::Atmosphere::ReferenceLevel,
        FlightTuning::Atmosphere::BottomRadiusKm,
        FlightTuning::Atmosphere::TopRadiusKm
    );

    // ==========================
    // Density Parameters
    // ==========================

    constants.densityParameters = XMFLOAT4(
        FlightTuning::Atmosphere::RayleighScaleHeightKm,
        FlightTuning::Atmosphere::MieScaleHeightKm,
        FlightTuning::Atmosphere::OzoneCenterHeightKm,
        FlightTuning::Atmosphere::OzoneHalfWidthKm
    );

    // ==========================
    // Extinction Parameters
    // ==========================

    constants.extinctionParameters = XMFLOAT4(
        FlightTuning::Atmosphere::RayleighScatteringR,
        FlightTuning::Atmosphere::RayleighScatteringG,
        FlightTuning::Atmosphere::RayleighScatteringB,
        FlightTuning::Atmosphere::MieExtinction
    );

    // ==========================
    // Sun Parameters
    // ==========================

    Vector3 sunDirection(
        FlightTuning::Atmosphere::SunDirectionX,
        FlightTuning::Atmosphere::SunDirectionY,
        FlightTuning::Atmosphere::SunDirectionZ
    );

    sunDirection.Normalize();

    constants.sunParameters = XMFLOAT4(
        sunDirection.x,
        sunDirection.y,
        sunDirection.z,
        FlightTuning::Atmosphere::SunIntensity
    );

    // ==========================
    // Scattering Parameters
    // ==========================

    constants.scatteringParameters = DirectX::XMFLOAT4(
        FlightTuning::Atmosphere::MieScattering,
        FlightTuning::Atmosphere::MiePhaseG,
        FlightTuning::Atmosphere::SunAngularRadiusDeg,
        FlightTuning::Atmosphere::SunDiskRadiance
    );

    // ==========================
    // Ozone Parameters
    // ==========================

    constants.ozoneParameters = DirectX::XMFLOAT4(
        FlightTuning::Atmosphere::OzoneAbsorptionR,
        FlightTuning::Atmosphere::OzoneAbsorptionG,
        FlightTuning::Atmosphere::OzoneAbsorptionB,
        FlightTuning::Atmosphere::OzoneStrength
    );

    // ==========================
    // Transmittance LUT Parameters
    // ==========================

    constants.transmittanceLUTParameters =
        DirectX::XMFLOAT4(
            static_cast<float>(
                FlightTuning::Atmosphere::
                TransmittanceLUTWidth
                ),
            static_cast<float>(
                FlightTuning::Atmosphere::
                TransmittanceLUTHeight
                ),
            m_transmittanceLUTGenerated
            ? 1.0f
            : 0.0f,
            static_cast<float>(
                FlightTuning::Atmosphere::
                TransmittanceLUTSampleCount
                )
        );

    // ==========================
    // Sky View LUT Parameters
    // ==========================

    constants.skyViewLUTParameters =
        DirectX::XMFLOAT4(
            static_cast<float>(
                FlightTuning::Atmosphere::
                SkyViewLUTWidth
                ),
            static_cast<float>(
                FlightTuning::Atmosphere::
                SkyViewLUTHeight
                ),
            m_skyViewLUTGenerated
            ? 1.0f
            : 0.0f,
            static_cast<float>(
                FlightTuning::Atmosphere::
                SkyViewLUTSampleCount
                )
        );

    // ==========================
    // Multi Scattering LUT Parameters
    // ==========================

    constants.multiScatteringLUTParameters =
        DirectX::XMFLOAT4(
            static_cast<float>(
                FlightTuning::Atmosphere::
                MultiScatteringLUTWidth
                ),
            static_cast<float>(
                FlightTuning::Atmosphere::
                MultiScatteringLUTHeight
                ),
            m_multiScatteringLUTGenerated
            ? 1.0f
            : 0.0f,
            FlightTuning::Atmosphere::
            MultiScatteringStrength
        );

    // ==========================
    // Multi Scattering Sampling Parameters
    // ==========================

    constants.multiScatteringSamplingParameters =
        DirectX::XMFLOAT4(
            static_cast<float>(
                FlightTuning::Atmosphere::
                MultiScatteringDirectionCount
                ),
            static_cast<float>(
                FlightTuning::Atmosphere::
                MultiScatteringSampleCount
                ),
            0.0f,
            0.0f
        );

    // ==========================
    // Aerial Perspective LUT Parameters
    // ==========================

    constants.aerialPerspectiveLUTParameters =
        DirectX::XMFLOAT4(
            static_cast<float>(
                FlightTuning::Atmosphere::
                AerialPerspectiveLUTWidth
                ),
            static_cast<float>(
                FlightTuning::Atmosphere::
                AerialPerspectiveLUTHeight
                ),
            static_cast<float>(
                FlightTuning::Atmosphere::
                AerialPerspectiveLUTDepth
                ),
            FlightTuning::Atmosphere::
            AerialPerspectiveMaxDistanceKm
        );

    // ==========================
    // Aerial Perspective Sampling Parameters
    // ==========================

    constants.aerialPerspectiveSamplingParameters =
        DirectX::XMFLOAT4(
            static_cast<float>(
                FlightTuning::Atmosphere::
                AerialPerspectiveSampleCount
                ),
            FlightTuning::Atmosphere::
            AerialPerspectiveStrength,
            m_aerialPerspectiveLUTGenerated
            ? 1.0f
            : 0.0f,
            0.0f
        );

    // ==========================
    // Update Constant Buffer
    // ==========================

    context->UpdateSubresource(
        m_constantBuffer.Get(),
        0,
        nullptr,
        &constants,
        0,
        0
    );

    // ==========================
    // Render States
    // ==========================

    context->OMSetBlendState(
        states->Opaque(),
        nullptr,
        0xFFFFFFFF
    );

    context->OMSetDepthStencilState(
        states->DepthNone(),
        0
    );

    context->RSSetState(
        states->CullNone()
    );

    // ==========================
    // Input Assembler
    // ==========================

    context->IASetInputLayout(
        nullptr
    );

    context->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );

    // ==========================
    // Shaders
    // ==========================

    context->VSSetShader(
        m_vertexShader.Get(),
        nullptr,
        0
    );

    context->HSSetShader(
        nullptr, nullptr, 0
    );

    context->DSSetShader(
        nullptr, nullptr, 0
    );

    context->GSSetShader(
        nullptr, nullptr, 0
    );

    context->PSSetShader(
        m_pixelShader.Get(),
        nullptr,
        0
    );

    // ==========================
    // Bind Constant Buffer
    // ==========================

    ID3D11Buffer* constantBuffer =
        m_constantBuffer.Get();

    context->PSSetConstantBuffers(
        0,
        1,
        &constantBuffer
    );

    // ==========================
    // Generate Transmittance LUT
    // ==========================

    if (FlightTuning::Atmosphere::
        EnableTransmittanceLUT &&
        !m_transmittanceLUTGenerated)
    {
        if (GenerateTransmittanceLUT(context))
        {
            // Update LUT Ready Flag.

            constants.transmittanceLUTParameters.z =
                1.0f;

            context->UpdateSubresource(
                m_constantBuffer.Get(),
                0,
                nullptr,
                &constants,
                0,
                0
            );
        }
    }

    // ==========================
    // Bind Transmittance LUT
    // ==========================

    if (m_transmittanceLUTGenerated)
    {
        ID3D11ShaderResourceView* lutSRV =
            m_transmittanceLUTSRV.Get();

        ID3D11SamplerState* lutSampler =
            m_transmittanceLUTSampler.Get();

        context->PSSetShaderResources(
            7,
            1,
            &lutSRV
        );

        context->PSSetSamplers(
            7,
            1,
            &lutSampler
        );
    }

    // ==========================
    // Generate Multi Scattering LUT
    // ==========================

    if (FlightTuning::Atmosphere::
        EnableMultiScatteringLUT &&
        !m_multiScatteringLUTGenerated)
    {
        GenerateMultiScatteringLUT(context);
    }

    // ==========================
    // Update Multi Scattering Ready Flag
    // ==========================

    const float multiScatteringReady =
        m_multiScatteringLUTGenerated
        ? 1.0f
        : 0.0f;

    if (constants.multiScatteringLUTParameters.z !=
        multiScatteringReady)
    {
        constants.multiScatteringLUTParameters.z =
            multiScatteringReady;

        context->UpdateSubresource(
            m_constantBuffer.Get(),
            0,
            nullptr,
            &constants,
            0,
            0
        );
    }

    // ==========================
    // Bind Multi Scattering LUT
    // ==========================

    ID3D11ShaderResourceView* multiScatteringSRV =
        m_multiScatteringLUTGenerated
        ? m_multiScatteringLUTSRV.Get()
        : nullptr;

    ID3D11SamplerState* multiScatteringSampler =
        m_multiScatteringLUTGenerated &&
        m_multiScatteringLUTSampler.Get() != nullptr
        ? m_multiScatteringLUTSampler.Get()
        : states->LinearClamp();

    context->PSSetShaderResources(
        9,
        1,
        &multiScatteringSRV
    );

    context->PSSetSamplers(
        9,
        1,
        &multiScatteringSampler
    );

    // ==========================
    // GPU Profiling
    // ==========================

    const bool measureGPUTime =
        FlightTuning::Atmosphere::EnableGPUProfiling &&
        !m_gpuQueryPending &&
        m_timestampDisjointQuery.Get() != nullptr &&
        m_timestampStartQuery.Get() != nullptr &&
        m_timestampEndQuery.Get() != nullptr;

    // ==========================
    // GPU Timestamp Start
    // ==========================

    if (measureGPUTime)
    {
        context->Begin(
            m_timestampDisjointQuery.Get()
        );

        context->End(
            m_timestampStartQuery.Get()
        );
    }

    // ==========================
    // Generate Sky View LUT
    // ==========================

    if (FlightTuning::Atmosphere::EnableSkyViewLUT)
    {
        m_skyViewLUTGenerated =
            GenerateSkyViewLUT(context);
    }
    else
    {
        m_skyViewLUTGenerated = false;
    }

    // ==========================
    // Update Sky View Ready Flag
    // ==========================

    const float skyViewReady =
        m_skyViewLUTGenerated
        ? 1.0f
        : 0.0f;

    if (constants.skyViewLUTParameters.z !=
        skyViewReady)
    {
        constants.skyViewLUTParameters.z =
            skyViewReady;

        context->UpdateSubresource(
            m_constantBuffer.Get(),
            0,
            nullptr,
            &constants,
            0,
            0
        );
    }

    // ==========================
    // Bind Sky View LUT
    // ==========================

    ID3D11ShaderResourceView* skyViewSRV =
        m_skyViewLUTGenerated
        ? m_skyViewLUTSRV.Get()
        : nullptr;

    ID3D11SamplerState* skyViewSampler =
        m_skyViewLUTGenerated &&
        m_skyViewLUTSampler.Get() != nullptr
        ? m_skyViewLUTSampler.Get()
        : states->LinearClamp();

    context->PSSetShaderResources(
        8,
        1,
        &skyViewSRV
    );

    context->PSSetSamplers(
        8,
        1,
        &skyViewSampler
    );

    // ==========================
    // Generate Aerial Perspective LUT
    // ==========================
    
    if (FlightTuning::Atmosphere::
        EnableAerialPerspectiveLUT)
    {
        m_aerialPerspectiveLUTGenerated =
            GenerateAerialPerspectiveLUT(
                context,
                constants
            );
    }
    else
    {
        m_aerialPerspectiveLUTGenerated = false;
    }

    // ==========================
    // Restore Constant Buffer
    // ==========================

    constants.aerialPerspectiveSamplingParameters.z =
        m_aerialPerspectiveLUTGenerated
        ? 1.0f
        : 0.0f;

    constants.aerialPerspectiveSamplingParameters.w =
        0.0f;

    context->UpdateSubresource(
        m_constantBuffer.Get(),
        0,
        nullptr,
        &constants,
        0,
        0
    );

    // ==========================
    // Bind Aerial Perspective LUT
    // ==========================

    ID3D11ShaderResourceView* apSRVs[2] =
    {
        m_aerialPerspectiveLUTGenerated
            ? m_aerialPerspectiveScattering.srv.Get()
            : nullptr,

        m_aerialPerspectiveLUTGenerated
            ? m_aerialPerspectiveTransmittance.srv.Get()
            : nullptr
    };

    ID3D11SamplerState* apSampler =
        m_aerialPerspectiveLUTGenerated &&
        m_aerialPerspectiveLUTSampler.Get() != nullptr
        ? m_aerialPerspectiveLUTSampler.Get()
        : states->LinearClamp();

    context->PSSetShaderResources(
        10,
        2,
        apSRVs
    );

    context->PSSetSamplers(
        10,
        1,
        &apSampler
    );

    // ==========================
    // Fullscreen Triangle
    // ==========================

    if (drawSky)
    {
        context->Draw(3, 0);
    }

    // ==========================
    // GPU Timestamp End
    // ==========================

    if (measureGPUTime)
    {
        context->End(
            m_timestampEndQuery.Get()
        );

        context->End(
            m_timestampDisjointQuery.Get()
        );

        m_gpuQueryPending = true;
    }

    // Unbind Atmosphere Constant Buffer
    ID3D11Buffer* nullBuffer = nullptr;

    context->PSSetConstantBuffers(
        0,
        1,
        &nullBuffer
    );

    // ==========================
    // Unbind Transmittance LUT
    // ==========================

    ID3D11ShaderResourceView* nullLUTSRV =
        nullptr;

    context->PSSetShaderResources(
        7,
        1,
        &nullLUTSRV
    );

    ID3D11SamplerState* nullLUTSampler =
        nullptr;

    context->PSSetSamplers(
        7,
        1,
        &nullLUTSampler
    );

    // ==========================
    // Unbind Sky View LUT
    // ==========================

    ID3D11ShaderResourceView* nullSkyViewSRV =
        nullptr;

    context->PSSetShaderResources(
        8,
        1,
        &nullSkyViewSRV
    );

    ID3D11SamplerState* nullSkyViewSampler =
        nullptr;

    context->PSSetSamplers(
        8,
        1,
        &nullSkyViewSampler
    );

    // ==========================
    // Unbind Multi Scattering LUT
    // ==========================

    ID3D11ShaderResourceView*
        nullMultiScatteringSRV = nullptr;

    context->PSSetShaderResources(
        9,
        1,
        &nullMultiScatteringSRV
    );

    ID3D11SamplerState*
        nullMultiScatteringSampler = nullptr;

    context->PSSetSamplers(
        9,
        1,
        &nullMultiScatteringSampler
    );

    // ==========================
    // Unbind Aerial Perspective LUT
    // ==========================

    ID3D11ShaderResourceView* nullAPSRVs[2] =
    {
        nullptr,
        nullptr
    };

    context->PSSetShaderResources(
        10,
        2,
        nullAPSRVs
    );

    ID3D11SamplerState* nullAPSampler =
        nullptr;

    context->PSSetSamplers(
        10,
        1,
        &nullAPSampler
    );
}

void AtmosphereRenderer::Release()
{
    ReleaseAerialPerspectiveLUT();

    ReleaseSkyViewLUT();

    ReleaseMultiScatteringLUT();

    ReleaseTransmittanceLUT();

    ReleaseGPUProfiling();

    m_constantBuffer.Reset();

    m_vertexShader.Reset();

    m_pixelShader.Reset();
}

// ==========================
// Initialize GPU Profiling
// ==========================

bool AtmosphereRenderer::InitializeGPUProfiling(
    ID3D11Device* device
)
{
    ReleaseGPUProfiling();

    if (!device)
    {
        return false;
    }

    D3D11_QUERY_DESC queryDesc{};

    queryDesc.MiscFlags = 0;

    // ==========================
    // Timestamp Disjoint Query
    // ==========================

    queryDesc.Query =
        D3D11_QUERY_TIMESTAMP_DISJOINT;

    HRESULT hr = device->CreateQuery(
        &queryDesc,
        m_timestampDisjointQuery.GetAddressOf()
    );

    if (FAILED(hr))
    {
        ReleaseGPUProfiling();
        return false;
    }

    // ==========================
    // Timestamp Start Query
    // ==========================

    queryDesc.Query =
        D3D11_QUERY_TIMESTAMP;

    hr = device->CreateQuery(
        &queryDesc,
        m_timestampStartQuery.GetAddressOf()
    );

    if (FAILED(hr))
    {
        ReleaseGPUProfiling();
        return false;
    }

    // ==========================
    // Timestamp End Query
    // ==========================

    hr = device->CreateQuery(
        &queryDesc,
        m_timestampEndQuery.GetAddressOf()
    );

    if (FAILED(hr))
    {
        ReleaseGPUProfiling();
        return false;
    }

    OutputDebugStringA(
        "[Atmosphere GPU] Profiling Initialized!\n"
    );

    return true;
}

// ==========================
// Collect GPU Profiling
// ==========================

void AtmosphereRenderer::CollectGPUProfiling(
    ID3D11DeviceContext* context
)
{
    if (!context ||
        !m_gpuQueryPending ||
        !m_timestampDisjointQuery.Get() ||
        !m_timestampStartQuery.Get() ||
        !m_timestampEndQuery.Get())
    {
        return;
    }

    // ==========================
    // Query Results
    // ==========================

    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT
        disjointData{};

    UINT64 startTimestamp = 0;
    UINT64 endTimestamp = 0;

    // Do not force the GPU to flush.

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

    // ==========================
    // Error Handling
    // ==========================

    if (FAILED(disjointResult) ||
        FAILED(startResult) ||
        FAILED(endResult))
    {
        OutputDebugStringA(
            "[Atmosphere GPU] GetData Failed!\n"
        );

        ReleaseGPUProfiling();
        return;
    }

    // ==========================
    // Wait Until Results Are Ready
    // ==========================

    if (disjointResult != S_OK ||
        startResult != S_OK ||
        endResult != S_OK)
    {
        return;
    }

    m_gpuQueryPending = false;

    // ==========================
    // Validate Results
    // ==========================

    if (disjointData.Disjoint ||
        disjointData.Frequency == 0 ||
        endTimestamp < startTimestamp)
    {
        return;
    }

    // ==========================
    // Calculate GPU Time
    // ==========================

    const double elapsedTicks =
        static_cast<double>(
            endTimestamp - startTimestamp
            );

    const double frequency =
        static_cast<double>(
            disjointData.Frequency
            );

    const double gpuTimeMs =
        elapsedTicks / frequency * 1000.0;

    // ==========================
    // Accumulate Statistics
    // ==========================

    m_gpuTimeSumMs += gpuTimeMs;

    if (gpuTimeMs > m_gpuTimeMaxMs)
    {
        m_gpuTimeMaxMs = gpuTimeMs;
    }

    ++m_gpuTimeSampleCount;

    // ==========================
    // Debug Output
    // ==========================

    if (m_gpuTimeSampleCount >=
        FlightTuning::Atmosphere::GPUProfilingSampleCount)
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
            "[Atmosphere GPU] Avg: %.3f ms / "
            "Max: %.3f ms / Samples: %d\n",
            averageGpuTimeMs,
            m_gpuTimeMaxMs,
            m_gpuTimeSampleCount
        );

        OutputDebugStringA(message);

        // Reset statistics.

        m_gpuTimeSumMs = 0.0;
        m_gpuTimeMaxMs = 0.0;
        m_gpuTimeSampleCount = 0;
    }
}

// ==========================
// Release GPU Profiling
// ==========================

void AtmosphereRenderer::ReleaseGPUProfiling()
{
    m_timestampDisjointQuery.Reset();
    m_timestampStartQuery.Reset();
    m_timestampEndQuery.Reset();

    m_gpuQueryPending = false;

    m_gpuTimeSumMs = 0.0;
    m_gpuTimeMaxMs = 0.0;
    m_gpuTimeSampleCount = 0;
}

// ==========================
// Initialize Transmittance LUT
// ==========================

bool AtmosphereRenderer::InitializeTransmittanceLUT(
    ID3D11Device* device
)
{
    ReleaseTransmittanceLUT();

    if (!device)
    {
        return false;
    }

    // ==========================
    // Texture Description
    // ==========================

    D3D11_TEXTURE2D_DESC textureDesc{};

    textureDesc.Width =
        FlightTuning::Atmosphere::TransmittanceLUTWidth;

    textureDesc.Height =
        FlightTuning::Atmosphere::TransmittanceLUTHeight;

    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;

    textureDesc.Format =
        DXGI_FORMAT_R16G16B16A16_FLOAT;

    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;

    textureDesc.Usage =
        D3D11_USAGE_DEFAULT;

    textureDesc.BindFlags =
        D3D11_BIND_RENDER_TARGET |
        D3D11_BIND_SHADER_RESOURCE;

    textureDesc.CPUAccessFlags = 0;
    textureDesc.MiscFlags = 0;

    // ==========================
    // Create Texture
    // ==========================

    HRESULT hr = device->CreateTexture2D(
        &textureDesc,
        nullptr,
        m_transmittanceLUTTexture.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Texture Creation Failed!\n"
        );

        ReleaseTransmittanceLUT();
        return false;
    }

    // ==========================
    // Create Render Target View
    // ==========================

    hr = device->CreateRenderTargetView(
        m_transmittanceLUTTexture.Get(),
        nullptr,
        m_transmittanceLUTRTV.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] RTV Creation Failed!\n"
        );

        ReleaseTransmittanceLUT();
        return false;
    }

    // ==========================
    // Create Shader Resource View
    // ==========================

    hr = device->CreateShaderResourceView(
        m_transmittanceLUTTexture.Get(),
        nullptr,
        m_transmittanceLUTSRV.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] SRV Creation Failed!\n"
        );

        ReleaseTransmittanceLUT();
        return false;
    }

    // ==========================
    // Create Sampler
    // ==========================

    D3D11_SAMPLER_DESC samplerDesc{};

    samplerDesc.Filter =
        D3D11_FILTER_MIN_MAG_MIP_LINEAR;

    samplerDesc.AddressU =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.AddressV =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.AddressW =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.MipLODBias = 0.0f;

    samplerDesc.MaxAnisotropy = 1;

    samplerDesc.ComparisonFunc =
        D3D11_COMPARISON_NEVER;

    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = 0.0f;

    hr = device->CreateSamplerState(
        &samplerDesc,
        m_transmittanceLUTSampler.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Sampler Creation Failed!\n"
        );

        ReleaseTransmittanceLUT();
        return false;
    }

    // ==========================
    // Transmittance LUT Shader
    // ==========================

    ComPtr<ID3DBlob> psBlob;

    hr = D3DReadFileToBlob(
        L"Assets/Shaders/TransmittanceLUTPS.cso",
        psBlob.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] PS Load Failed!\n"
        );

        ReleaseTransmittanceLUT();
        return false;
    }

    hr = device->CreatePixelShader(
        psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr,
        m_transmittanceLUTPixelShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] PS Creation Failed!\n"
        );

        ReleaseTransmittanceLUT();
        return false;
    }

    // ==========================
    // Initialize State
    // ==========================

    m_transmittanceLUTGenerated = false;

    // ==========================
    // Debug Output
    // ==========================

    char message[256]{};

    std::snprintf(
        message,
        sizeof(message),
        "[Atmosphere LUT] Transmittance Resources "
        "Initialized! (%u x %u)\n",
        FlightTuning::Atmosphere::TransmittanceLUTWidth,
        FlightTuning::Atmosphere::TransmittanceLUTHeight
    );

    OutputDebugStringA(message);

    return true;
}

// ==========================
// Generate Transmittance LUT
// ==========================

bool AtmosphereRenderer::GenerateTransmittanceLUT(
    ID3D11DeviceContext* context
)
{
    if (!context)
    {
        return false;
    }

    if (m_transmittanceLUTGenerated)
    {
        return true;
    }

    if (!m_transmittanceLUTRTV.Get() ||
        !m_transmittanceLUTSRV.Get() ||
        !m_transmittanceLUTPixelShader.Get())
    {
        return false;
    }

    // ==========================
    // Save Render Targets
    // ==========================

    constexpr UINT maxRTVCount =
        D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;

    ID3D11RenderTargetView*
        previousRTVs[maxRTVCount]{};

    ID3D11DepthStencilView*
        previousDSV = nullptr;

    context->OMGetRenderTargets(
        maxRTVCount,
        previousRTVs,
        &previousDSV
    );

    // ==========================
    // Save Viewports
    // ==========================

    D3D11_VIEWPORT previousViewports[
        D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE
    ]{};

        UINT previousViewportCount =
            D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;

        context->RSGetViewports(
            &previousViewportCount,
            previousViewports
        );

        // ==========================
        // Unbind LUT SRV
        // ==========================

        ID3D11ShaderResourceView*
            nullSRV = nullptr;

        context->PSSetShaderResources(
            7,
            1,
            &nullSRV
        );

        // ==========================
        // Set LUT Render Target
        // ==========================

        ID3D11RenderTargetView* lutRTV =
            m_transmittanceLUTRTV.Get();

        context->OMSetRenderTargets(
            1,
            &lutRTV,
            nullptr
        );

        // ==========================
        // Set LUT Viewport
        // ==========================

        D3D11_VIEWPORT lutViewport{};

        lutViewport.TopLeftX = 0.0f;
        lutViewport.TopLeftY = 0.0f;

        lutViewport.Width =
            static_cast<float>(
                FlightTuning::Atmosphere::
                TransmittanceLUTWidth
                );

        lutViewport.Height =
            static_cast<float>(
                FlightTuning::Atmosphere::
                TransmittanceLUTHeight
                );

        lutViewport.MinDepth = 0.0f;
        lutViewport.MaxDepth = 1.0f;

        context->RSSetViewports(
            1,
            &lutViewport
        );

        // ==========================
        // Set LUT Pixel Shader
        // ==========================

        context->PSSetShader(
            m_transmittanceLUTPixelShader.Get(),
            nullptr,
            0
        );

        // ==========================
        // Generate LUT
        // ==========================

        context->Draw(3, 0);

        // ==========================
        // Restore Render Targets
        // ==========================

        context->OMSetRenderTargets(
            maxRTVCount,
            previousRTVs,
            previousDSV
        );

        // ==========================
        // Restore Viewports
        // ==========================

        context->RSSetViewports(
            previousViewportCount,
            previousViewports
        );

        // ==========================
        // Restore Atmosphere Shader
        // ==========================

        context->PSSetShader(
            m_pixelShader.Get(),
            nullptr,
            0
        );

        // ==========================
        // Release Saved References
        // ==========================

        for (UINT i = 0; i < maxRTVCount; ++i)
        {
            if (previousRTVs[i])
            {
                previousRTVs[i]->Release();
            }
        }

        if (previousDSV)
        {
            previousDSV->Release();
        }

        // ==========================
        // Generation Complete
        // ==========================

        m_transmittanceLUTGenerated = true;

        OutputDebugStringA(
            "[Atmosphere LUT] Transmittance LUT Generated!\n"
        );

        return true;
}

// ==========================
// Release Transmittance LUT
// ==========================

void AtmosphereRenderer::ReleaseTransmittanceLUT()
{
    m_transmittanceLUTPixelShader.Reset();

    m_transmittanceLUTSampler.Reset();

    m_transmittanceLUTSRV.Reset();

    m_transmittanceLUTRTV.Reset();

    m_transmittanceLUTTexture.Reset();

    m_transmittanceLUTGenerated = false;
}

// ==========================
// Initialize Sky View LUT
// ==========================

bool AtmosphereRenderer::InitializeSkyViewLUT(
    ID3D11Device* device
)
{
    ReleaseSkyViewLUT();

    if (!device)
    {
        return false;
    }

    // ==========================
    // Texture Description
    // ==========================

    D3D11_TEXTURE2D_DESC textureDesc{};

    textureDesc.Width =
        FlightTuning::Atmosphere::SkyViewLUTWidth;

    textureDesc.Height =
        FlightTuning::Atmosphere::SkyViewLUTHeight;

    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;

    textureDesc.Format =
        DXGI_FORMAT_R16G16B16A16_FLOAT;

    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;

    textureDesc.Usage =
        D3D11_USAGE_DEFAULT;

    textureDesc.BindFlags =
        D3D11_BIND_RENDER_TARGET |
        D3D11_BIND_SHADER_RESOURCE;

    textureDesc.CPUAccessFlags = 0;
    textureDesc.MiscFlags = 0;

    // ==========================
    // Create Texture
    // ==========================

    HRESULT hr = device->CreateTexture2D(
        &textureDesc,
        nullptr,
        m_skyViewLUTTexture.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Sky View Texture Creation Failed!\n"
        );

        ReleaseSkyViewLUT();
        return false;
    }

    // ==========================
    // Create Render Target View
    // ==========================

    hr = device->CreateRenderTargetView(
        m_skyViewLUTTexture.Get(),
        nullptr,
        m_skyViewLUTRTV.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Sky View RTV Creation Failed!\n"
        );

        ReleaseSkyViewLUT();
        return false;
    }

    // ==========================
    // Create Shader Resource View
    // ==========================

    hr = device->CreateShaderResourceView(
        m_skyViewLUTTexture.Get(),
        nullptr,
        m_skyViewLUTSRV.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Sky View SRV Creation Failed!\n"
        );

        ReleaseSkyViewLUT();
        return false;
    }

    // ==========================
    // Create Sampler
    // ==========================

    D3D11_SAMPLER_DESC samplerDesc{};

    samplerDesc.Filter =
        D3D11_FILTER_MIN_MAG_MIP_LINEAR;

    samplerDesc.AddressU =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.AddressV =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.AddressW =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.MipLODBias = 0.0f;
    samplerDesc.MaxAnisotropy = 1;

    samplerDesc.ComparisonFunc =
        D3D11_COMPARISON_NEVER;

    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = 0.0f;

    hr = device->CreateSamplerState(
        &samplerDesc,
        m_skyViewLUTSampler.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Sky View Sampler Creation Failed!\n"
        );

        ReleaseSkyViewLUT();
        return false;
    }

    // ==========================
    // Sky View LUT Pixel Shader
    // ==========================

    ComPtr<ID3DBlob> psBlob;

    hr = D3DReadFileToBlob(
        L"Assets/Shaders/SkyViewLUTPS.cso",
        psBlob.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Sky View PS Load Failed!\n"
        );

        ReleaseSkyViewLUT();
        return false;
    }

    hr = device->CreatePixelShader(
        psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr,
        m_skyViewLUTPixelShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Sky View PS Creation Failed!\n"
        );

        ReleaseSkyViewLUT();
        return false;
    }

    OutputDebugStringA(
        "[Atmosphere LUT] Sky View PS Initialized!\n"
    );

    // ==========================
    // Initialize State
    // ==========================

    m_skyViewLUTGenerated = false;

    // ==========================
    // Debug Output
    // ==========================

    char message[256]{};

    std::snprintf(
        message,
        sizeof(message),
        "[Atmosphere LUT] Sky View Resources "
        "Initialized! (%u x %u)\n",
        FlightTuning::Atmosphere::SkyViewLUTWidth,
        FlightTuning::Atmosphere::SkyViewLUTHeight
    );

    OutputDebugStringA(message);

    return true;
}

// ==========================
// Generate Sky View LUT
// ==========================

bool AtmosphereRenderer::GenerateSkyViewLUT(
    ID3D11DeviceContext* context
)
{
    if (!context)
    {
        return false;
    }

    if (!m_skyViewLUTRTV.Get() ||
        !m_skyViewLUTSRV.Get() ||
        !m_skyViewLUTSampler.Get() ||
        !m_skyViewLUTPixelShader.Get())
    {
        return false;
    }

    // ==========================
    // Save Render Targets
    // ==========================

    constexpr UINT maxRTVCount =
        D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;

    ID3D11RenderTargetView*
        previousRTVs[maxRTVCount]{};

    ID3D11DepthStencilView*
        previousDSV = nullptr;

    context->OMGetRenderTargets(
        maxRTVCount,
        previousRTVs,
        &previousDSV
    );

    // ==========================
    // Save Viewports
    // ==========================

    D3D11_VIEWPORT previousViewports[
        D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE
    ]{};

        UINT previousViewportCount =
            D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;

        context->RSGetViewports(
            &previousViewportCount,
            previousViewports
        );

        // ==========================
        // Unbind Sky View LUT SRV
        // ==========================

        ID3D11ShaderResourceView*
            nullSRV = nullptr;

        context->PSSetShaderResources(
            8,
            1,
            &nullSRV
        );

        // ==========================
        // Set Sky View Render Target
        // ==========================

        ID3D11RenderTargetView* lutRTV =
            m_skyViewLUTRTV.Get();

        context->OMSetRenderTargets(
            1,
            &lutRTV,
            nullptr
        );

        // ==========================
        // Set Sky View Viewport
        // ==========================

        D3D11_VIEWPORT lutViewport{};

        lutViewport.TopLeftX = 0.0f;
        lutViewport.TopLeftY = 0.0f;

        lutViewport.Width =
            static_cast<float>(
                FlightTuning::Atmosphere::
                SkyViewLUTWidth
                );

        lutViewport.Height =
            static_cast<float>(
                FlightTuning::Atmosphere::
                SkyViewLUTHeight
                );

        lutViewport.MinDepth = 0.0f;
        lutViewport.MaxDepth = 1.0f;

        context->RSSetViewports(
            1,
            &lutViewport
        );

        // ==========================
        // Set Sky View Pixel Shader
        // ==========================

        context->PSSetShader(
            m_skyViewLUTPixelShader.Get(),
            nullptr,
            0
        );

        // ==========================
        // Generate Sky View LUT
        // ==========================

        context->Draw(3, 0);

        // ==========================
        // Restore Render Targets
        // ==========================

        context->OMSetRenderTargets(
            maxRTVCount,
            previousRTVs,
            previousDSV
        );

        // ==========================
        // Restore Viewports
        // ==========================

        context->RSSetViewports(
            previousViewportCount,
            previousViewports
        );

        // ==========================
        // Restore Atmosphere Shader
        // ==========================

        context->PSSetShader(
            m_pixelShader.Get(),
            nullptr,
            0
        );

        // ==========================
        // Release Saved References
        // ==========================

        for (UINT i = 0; i < maxRTVCount; ++i)
        {
            if (previousRTVs[i])
            {
                previousRTVs[i]->Release();
            }
        }

        if (previousDSV)
        {
            previousDSV->Release();
        }

        // ==========================
        // Generation Complete
        // ==========================

        if (!m_skyViewLUTGenerated)
        {
            OutputDebugStringA(
                "[Atmosphere LUT] Sky View LUT Generated!\n"
            );
        }

        m_skyViewLUTGenerated = true;

        return true;
}

// ==========================
// Release Sky View LUT
// ==========================

void AtmosphereRenderer::ReleaseSkyViewLUT()
{
    m_skyViewLUTPixelShader.Reset();

    m_skyViewLUTSampler.Reset();

    m_skyViewLUTSRV.Reset();

    m_skyViewLUTRTV.Reset();

    m_skyViewLUTTexture.Reset();

    m_skyViewLUTGenerated = false;
}

// ==========================
// Initialize Multi Scattering LUT
// ==========================

bool AtmosphereRenderer::InitializeMultiScatteringLUT(
    ID3D11Device* device
)
{
    ReleaseMultiScatteringLUT();

    if (!device)
    {
        return false;
    }

    // ==========================
    // Texture Description
    // ==========================

    D3D11_TEXTURE2D_DESC textureDesc{};

    textureDesc.Width =
        FlightTuning::Atmosphere::
        MultiScatteringLUTWidth;

    textureDesc.Height =
        FlightTuning::Atmosphere::
        MultiScatteringLUTHeight;

    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;

    textureDesc.Format =
        DXGI_FORMAT_R16G16B16A16_FLOAT;

    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;

    textureDesc.Usage =
        D3D11_USAGE_DEFAULT;

    textureDesc.BindFlags =
        D3D11_BIND_RENDER_TARGET |
        D3D11_BIND_SHADER_RESOURCE;

    textureDesc.CPUAccessFlags = 0;
    textureDesc.MiscFlags = 0;

    // ==========================
    // Create Texture
    // ==========================

    HRESULT hr = device->CreateTexture2D(
        &textureDesc,
        nullptr,
        m_multiScatteringLUTTexture.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Multi Scattering "
            "Texture Creation Failed!\n"
        );

        ReleaseMultiScatteringLUT();
        return false;
    }

    // ==========================
    // Create Render Target View
    // ==========================

    hr = device->CreateRenderTargetView(
        m_multiScatteringLUTTexture.Get(),
        nullptr,
        m_multiScatteringLUTRTV.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Multi Scattering "
            "RTV Creation Failed!\n"
        );

        ReleaseMultiScatteringLUT();
        return false;
    }

    // ==========================
    // Create Shader Resource View
    // ==========================

    hr = device->CreateShaderResourceView(
        m_multiScatteringLUTTexture.Get(),
        nullptr,
        m_multiScatteringLUTSRV.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Multi Scattering "
            "SRV Creation Failed!\n"
        );

        ReleaseMultiScatteringLUT();
        return false;
    }

    // ==========================
    // Create Sampler
    // ==========================

    D3D11_SAMPLER_DESC samplerDesc{};

    samplerDesc.Filter =
        D3D11_FILTER_MIN_MAG_MIP_LINEAR;

    samplerDesc.AddressU =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.AddressV =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.AddressW =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.MipLODBias = 0.0f;
    samplerDesc.MaxAnisotropy = 1;

    samplerDesc.ComparisonFunc =
        D3D11_COMPARISON_NEVER;

    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = 0.0f;

    hr = device->CreateSamplerState(
        &samplerDesc,
        m_multiScatteringLUTSampler.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Multi Scattering "
            "Sampler Creation Failed!\n"
        );

        ReleaseMultiScatteringLUT();
        return false;
    }

    // ==========================
    // Multi Scattering LUT Pixel Shader
    // ==========================

    ComPtr<ID3DBlob> psBlob;

    hr = D3DReadFileToBlob(
        L"Assets/Shaders/MultiScatteringLUTPS.cso",
        psBlob.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Multi Scattering "
            "PS Load Failed!\n"
        );

        ReleaseMultiScatteringLUT();
        return false;
    }

    hr = device->CreatePixelShader(
        psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr,
        m_multiScatteringLUTPixelShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Multi Scattering "
            "PS Creation Failed!\n"
        );

        ReleaseMultiScatteringLUT();
        return false;
    }

    OutputDebugStringA(
        "[Atmosphere LUT] Multi Scattering "
        "PS Initialized!\n"
    );

    // ==========================
    // Initialize State
    // ==========================

    m_multiScatteringLUTGenerated = false;

    // ==========================
    // Debug Output
    // ==========================

    char message[256]{};

    std::snprintf(
        message,
        sizeof(message),
        "[Atmosphere LUT] Multi Scattering Resources "
        "Initialized! (%u x %u)\n",
        FlightTuning::Atmosphere::
        MultiScatteringLUTWidth,
        FlightTuning::Atmosphere::
        MultiScatteringLUTHeight
    );

    OutputDebugStringA(message);

    return true;
}

// ==========================
// Generate Multi Scattering LUT
// ==========================

bool AtmosphereRenderer::GenerateMultiScatteringLUT(
    ID3D11DeviceContext* context
)
{
    if (!context)
    {
        return false;
    }

    if (m_multiScatteringLUTGenerated)
    {
        return true;
    }

    // ==========================
    // Validate Resources
    // ==========================

    if (!m_multiScatteringLUTRTV.Get() ||
        !m_multiScatteringLUTSRV.Get() ||
        !m_multiScatteringLUTSampler.Get() ||
        !m_multiScatteringLUTPixelShader.Get())
    {
        return false;
    }

    // Multi Scattering LUT requires Transmittance LUT.

    if (!m_transmittanceLUTGenerated ||
        !m_transmittanceLUTSRV.Get() ||
        !m_transmittanceLUTSampler.Get())
    {
        return false;
    }

    // ==========================
    // Save Render Targets
    // ==========================

    constexpr UINT maxRTVCount =
        D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;

    ID3D11RenderTargetView*
        previousRTVs[maxRTVCount]{};

    ID3D11DepthStencilView*
        previousDSV = nullptr;

    context->OMGetRenderTargets(
        maxRTVCount,
        previousRTVs,
        &previousDSV
    );

    // ==========================
    // Save Viewports
    // ==========================

    D3D11_VIEWPORT previousViewports[
        D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE
    ]{};

        UINT previousViewportCount =
            D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;

        context->RSGetViewports(
            &previousViewportCount,
            previousViewports
        );

        // ==========================
        // Unbind Multi Scattering SRV
        // ==========================

        ID3D11ShaderResourceView*
            nullSRV = nullptr;

        context->PSSetShaderResources(
            9,
            1,
            &nullSRV
        );

        // ==========================
        // Set LUT Render Target
        // ==========================

        ID3D11RenderTargetView* lutRTV =
            m_multiScatteringLUTRTV.Get();

        context->OMSetRenderTargets(
            1,
            &lutRTV,
            nullptr
        );

        // Clear RGB and validity alpha.

        const float clearColor[4] =
        {
            0.0f, 0.0f, 0.0f, 0.0f
        };

        context->ClearRenderTargetView(
            lutRTV,
            clearColor
        );

        // ==========================
        // Set LUT Viewport
        // ==========================

        D3D11_VIEWPORT lutViewport{};

        lutViewport.TopLeftX = 0.0f;
        lutViewport.TopLeftY = 0.0f;

        lutViewport.Width =
            static_cast<float>(
                FlightTuning::Atmosphere::
                MultiScatteringLUTWidth
                );

        lutViewport.Height =
            static_cast<float>(
                FlightTuning::Atmosphere::
                MultiScatteringLUTHeight
                );

        lutViewport.MinDepth = 0.0f;
        lutViewport.MaxDepth = 1.0f;

        context->RSSetViewports(
            1,
            &lutViewport
        );

        // ==========================
        // Set Multi Scattering Shader
        // ==========================

        context->PSSetShader(
            m_multiScatteringLUTPixelShader.Get(),
            nullptr,
            0
        );

        // ==========================
        // Generate Multi Scattering LUT
        // ==========================

        context->Draw(3, 0);

        // ==========================
        // Restore Render Targets
        // ==========================

        context->OMSetRenderTargets(
            maxRTVCount,
            previousRTVs,
            previousDSV
        );

        // ==========================
        // Restore Viewports
        // ==========================

        context->RSSetViewports(
            previousViewportCount,
            previousViewports
        );

        // ==========================
        // Restore Atmosphere Shader
        // ==========================

        context->PSSetShader(
            m_pixelShader.Get(),
            nullptr,
            0
        );

        // ==========================
        // Release Saved References
        // ==========================

        for (UINT i = 0; i < maxRTVCount; ++i)
        {
            if (previousRTVs[i])
            {
                previousRTVs[i]->Release();
            }
        }

        if (previousDSV)
        {
            previousDSV->Release();
        }

        // ==========================
        // Generation Complete
        // ==========================

        m_multiScatteringLUTGenerated = true;

        OutputDebugStringA(
            "[Atmosphere LUT] Multi Scattering LUT Generated!\n"
        );

        return true;
}

// ==========================
// Release Multi Scattering LUT
// ==========================

void AtmosphereRenderer::ReleaseMultiScatteringLUT()
{
    m_multiScatteringLUTPixelShader.Reset();

    m_multiScatteringLUTSampler.Reset();

    m_multiScatteringLUTSRV.Reset();

    m_multiScatteringLUTRTV.Reset();

    m_multiScatteringLUTTexture.Reset();

    m_multiScatteringLUTGenerated = false;
}

// ==========================
// Initialize Aerial Perspective LUT
// ==========================

bool AtmosphereRenderer::InitializeAerialPerspectiveLUT(
    ID3D11Device* device
)
{
    ReleaseAerialPerspectiveLUT();

    if (!device)
    {
        return false;
    }

    // ==========================
    // Texture Description
    // ==========================

    D3D11_TEXTURE3D_DESC textureDesc{};

    textureDesc.Width =
        FlightTuning::Atmosphere::
        AerialPerspectiveLUTWidth;

    textureDesc.Height =
        FlightTuning::Atmosphere::
        AerialPerspectiveLUTHeight;

    textureDesc.Depth =
        FlightTuning::Atmosphere::
        AerialPerspectiveLUTDepth;

    textureDesc.MipLevels = 1;

    textureDesc.Format =
        DXGI_FORMAT_R16G16B16A16_FLOAT;

    textureDesc.Usage =
        D3D11_USAGE_DEFAULT;

    textureDesc.BindFlags =
        D3D11_BIND_RENDER_TARGET |
        D3D11_BIND_SHADER_RESOURCE;

    textureDesc.CPUAccessFlags = 0;
    textureDesc.MiscFlags = 0;

    // ==========================
    // Volume Creation
    // ==========================

    const auto createVolume =
        [&](AerialPerspectiveVolume& volume) -> bool
        {
            // ==========================
            // Create Texture3D
            // ==========================

            HRESULT hr = device->CreateTexture3D(
                &textureDesc,
                nullptr,
                volume.texture.GetAddressOf()
            );

            if (FAILED(hr))
            {
                OutputDebugStringA(
                    "[Atmosphere LUT] AP Texture3D "
                    "Creation Failed!\n"
                );

                return false;
            }

            // ==========================
            // Create Shader Resource View
            // ==========================

            D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};

            srvDesc.Format =
                textureDesc.Format;

            srvDesc.ViewDimension =
                D3D11_SRV_DIMENSION_TEXTURE3D;

            srvDesc.Texture3D.MostDetailedMip = 0;
            srvDesc.Texture3D.MipLevels = 1;

            hr = device->CreateShaderResourceView(
                volume.texture.Get(),
                &srvDesc,
                volume.srv.GetAddressOf()
            );

            if (FAILED(hr))
            {
                OutputDebugStringA(
                    "[Atmosphere LUT] AP SRV "
                    "Creation Failed!\n"
                );

                return false;
            }

            // ==========================
            // Create Slice RTVs
            // ==========================

            volume.sliceRTVs.resize(
                textureDesc.Depth
            );

            for (UINT slice = 0;
                slice < textureDesc.Depth;
                ++slice)
            {
                D3D11_RENDER_TARGET_VIEW_DESC
                    rtvDesc{};

                rtvDesc.Format =
                    textureDesc.Format;

                rtvDesc.ViewDimension =
                    D3D11_RTV_DIMENSION_TEXTURE3D;

                rtvDesc.Texture3D.MipSlice = 0;

                rtvDesc.Texture3D.FirstWSlice =
                    slice;

                rtvDesc.Texture3D.WSize = 1;

                hr = device->CreateRenderTargetView(
                    volume.texture.Get(),
                    &rtvDesc,
                    volume.sliceRTVs[slice].GetAddressOf()
                );

                if (FAILED(hr))
                {
                    OutputDebugStringA(
                        "[Atmosphere LUT] AP Slice RTV "
                        "Creation Failed!\n"
                    );

                    return false;
                }
            }

            return true;
        };

    // ==========================
    // Create In-scattering Volume
    // ==========================

    if (!createVolume(
        m_aerialPerspectiveScattering))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] AP Scattering "
            "Volume Creation Failed!\n"
        );

        ReleaseAerialPerspectiveLUT();
        return false;
    }

    // ==========================
    // Create Transmittance Volume
    // ==========================

    if (!createVolume(
        m_aerialPerspectiveTransmittance))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] AP Transmittance "
            "Volume Creation Failed!\n"
        );

        ReleaseAerialPerspectiveLUT();
        return false;
    }

    // ==========================
    // Create Shared Sampler
    // ==========================

    D3D11_SAMPLER_DESC samplerDesc{};

    samplerDesc.Filter =
        D3D11_FILTER_MIN_MAG_MIP_LINEAR;

    samplerDesc.AddressU =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.AddressV =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.AddressW =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.MipLODBias = 0.0f;
    samplerDesc.MaxAnisotropy = 1;

    samplerDesc.ComparisonFunc =
        D3D11_COMPARISON_NEVER;

    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = 0.0f;

    HRESULT hr = device->CreateSamplerState(
        &samplerDesc,
        m_aerialPerspectiveLUTSampler.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] AP Sampler "
            "Creation Failed!\n"
        );

        ReleaseAerialPerspectiveLUT();
        return false;
    }

    // ==========================
    // Aerial Perspective LUT Pixel Shader
    // ==========================

    Microsoft::WRL::ComPtr<ID3DBlob> psBlob;

    hr = D3DReadFileToBlob(
        L"Assets/Shaders/AerialPerspectiveLUTPS.cso",
        psBlob.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Aerial Perspective "
            "PS Load Failed!\n"
        );

        ReleaseAerialPerspectiveLUT();
        return false;
    }

    hr = device->CreatePixelShader(
        psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr,
        m_aerialPerspectiveLUTPixelShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Atmosphere LUT] Aerial Perspective "
            "PS Creation Failed!\n"
        );

        ReleaseAerialPerspectiveLUT();
        return false;
    }

    OutputDebugStringA(
        "[Atmosphere LUT] Aerial Perspective "
        "PS Initialized!\n"
    );

    // ==========================
    // Initialize State
    // ==========================

    m_aerialPerspectiveLUTGenerated = false;

    // ==========================
    // Debug Output
    // ==========================

    char message[256]{};

    std::snprintf(
        message,
        sizeof(message),
        "[Atmosphere LUT] Aerial Perspective "
        "Resources Initialized! (%u x %u x %u / "
        "2 Volumes / %u Slice RTVs)\n",
        textureDesc.Width,
        textureDesc.Height,
        textureDesc.Depth,
        textureDesc.Depth * 2
    );

    OutputDebugStringA(message);

    return true;
}

// ==========================
// Generate Aerial Perspective LUT
// ==========================

bool AtmosphereRenderer::GenerateAerialPerspectiveLUT(
    ID3D11DeviceContext* context,
    const AtmosphereConstants& constants
)
{
    if (!context)
    {
        return false;
    }

    // ==========================
    // Validate Resources
    // ==========================

    if (!m_aerialPerspectiveLUTPixelShader.Get() ||
        !m_aerialPerspectiveScattering.srv.Get() ||
        !m_aerialPerspectiveTransmittance.srv.Get() ||
        !m_aerialPerspectiveLUTSampler.Get() ||
        !m_constantBuffer.Get())
    {
        return false;
    }

    // Require Transmittance LUT.

    if (!m_transmittanceLUTGenerated ||
        !m_transmittanceLUTSRV.Get() ||
        !m_transmittanceLUTSampler.Get())
    {
        return false;
    }

    const UINT depth =
        FlightTuning::Atmosphere::
        AerialPerspectiveLUTDepth;

    if (m_aerialPerspectiveScattering.sliceRTVs.size()
        != depth ||
        m_aerialPerspectiveTransmittance.sliceRTVs.size()
        != depth)
    {
        return false;
    }

    for (UINT slice = 0; slice < depth; ++slice)
    {
        if (!m_aerialPerspectiveScattering
            .sliceRTVs[slice].Get() ||
            !m_aerialPerspectiveTransmittance
            .sliceRTVs[slice].Get())
        {
            return false;
        }
    }

    const bool firstGeneration =
        !m_aerialPerspectiveLUTGenerated;

    // ==========================
    // Save Render Targets
    // ==========================

    constexpr UINT maxRTVCount =
        D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;

    ID3D11RenderTargetView*
        previousRTVs[maxRTVCount]{};

    ID3D11DepthStencilView*
        previousDSV = nullptr;

    context->OMGetRenderTargets(
        maxRTVCount,
        previousRTVs,
        &previousDSV
    );

    // ==========================
    // Save Viewports
    // ==========================

    D3D11_VIEWPORT previousViewports[
        D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE
    ]{};

        UINT previousViewportCount =
            D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;

        context->RSGetViewports(
            &previousViewportCount,
            previousViewports
        );

        // ==========================
        // Unbind AP Shader Resources
        // ==========================

        ID3D11ShaderResourceView* nullSRVs[2] =
        {
            nullptr,
            nullptr
        };

        context->PSSetShaderResources(
            10,
            2,
            nullSRVs
        );

        // ==========================
        // Set LUT Viewport
        // ==========================

        D3D11_VIEWPORT lutViewport{};

        lutViewport.TopLeftX = 0.0f;
        lutViewport.TopLeftY = 0.0f;

        lutViewport.Width =
            static_cast<float>(
                FlightTuning::Atmosphere::
                AerialPerspectiveLUTWidth
                );

        lutViewport.Height =
            static_cast<float>(
                FlightTuning::Atmosphere::
                AerialPerspectiveLUTHeight
                );

        lutViewport.MinDepth = 0.0f;
        lutViewport.MaxDepth = 1.0f;

        context->RSSetViewports(
            1,
            &lutViewport
        );

        // ==========================
        // Set AP LUT Pixel Shader
        // ==========================

        context->PSSetShader(
            m_aerialPerspectiveLUTPixelShader.Get(),
            nullptr,
            0
        );

        // ==========================
        // Local Constant Buffer Data
        // ==========================

        AtmosphereConstants sliceConstants =
            constants;

        sliceConstants
            .aerialPerspectiveSamplingParameters.z =
            0.0f;

        // ==========================
        // Generate All Slices
        // ==========================

        for (UINT slice = 0; slice < depth; ++slice)
        {
            // ==========================
            // Set MRT
            // ==========================

            ID3D11RenderTargetView* rtvs[2] =
            {
                m_aerialPerspectiveScattering
                    .sliceRTVs[slice].Get(),

                m_aerialPerspectiveTransmittance
                    .sliceRTVs[slice].Get()
            };

            context->OMSetRenderTargets(
                2,
                rtvs,
                nullptr
            );

            // ==========================
            // Initialize First Frame
            // ==========================

            if (firstGeneration)
            {
                const float clearScattering[4] =
                {
                    0.0f, 0.0f, 0.0f, 0.0f
                };

                const float clearTransmittance[4] =
                {
                    1.0f, 1.0f, 1.0f, 0.0f
                };

                context->ClearRenderTargetView(
                    rtvs[0],
                    clearScattering
                );

                context->ClearRenderTargetView(
                    rtvs[1],
                    clearTransmittance
                );
            }

            // ==========================
            // Update Slice Index
            // ==========================

            sliceConstants
                .aerialPerspectiveSamplingParameters.w =
                static_cast<float>(slice);

            context->UpdateSubresource(
                m_constantBuffer.Get(),
                0,
                nullptr,
                &sliceConstants,
                0,
                0
            );

            // ==========================
            // Generate Slice
            // ==========================

            context->Draw(3, 0);
        }

        // ==========================
        // Restore Render Targets
        // ==========================

        context->OMSetRenderTargets(
            maxRTVCount,
            previousRTVs,
            previousDSV
        );

        // ==========================
        // Restore Viewports
        // ==========================

        context->RSSetViewports(
            previousViewportCount,
            previousViewports
        );

        // ==========================
        // Restore Atmosphere Shader
        // ==========================

        context->PSSetShader(
            m_pixelShader.Get(),
            nullptr,
            0
        );

        // ==========================
        // Release Saved References
        // ==========================

        for (UINT i = 0; i < maxRTVCount; ++i)
        {
            if (previousRTVs[i])
            {
                previousRTVs[i]->Release();
            }
        }

        if (previousDSV)
        {
            previousDSV->Release();
        }

        // ==========================
        // First Generation Log
        // ==========================

        if (firstGeneration)
        {
            OutputDebugStringA(
                "[Atmosphere LUT] Aerial Perspective "
                "LUT Generated!\n"
            );
        }

        return true;
}

// ==========================
// Release Aerial Perspective LUT
// ==========================

void AtmosphereRenderer::ReleaseAerialPerspectiveLUT()
{
    // ==========================
    // Release Pixel Shader
    // ==========================

    m_aerialPerspectiveLUTPixelShader.Reset();

    // ==========================
    // Release In-scattering Volume
    // ==========================

    m_aerialPerspectiveScattering.sliceRTVs.clear();

    m_aerialPerspectiveScattering.srv.Reset();

    m_aerialPerspectiveScattering.texture.Reset();

    // ==========================
    // Release Transmittance Volume
    // ==========================

    m_aerialPerspectiveTransmittance.sliceRTVs.clear();

    m_aerialPerspectiveTransmittance.srv.Reset();

    m_aerialPerspectiveTransmittance.texture.Reset();

    // ==========================
    // Release Shared Sampler
    // ==========================

    m_aerialPerspectiveLUTSampler.Reset();

    // ==========================
    // Reset State
    // ==========================

    m_aerialPerspectiveLUTGenerated = false;
}

// ==========================
// Bind Aerial Perspective for Scene
// ==========================

bool AtmosphereRenderer::BindAerialPerspectiveForScene(
    ID3D11DeviceContext* context,
    ID3D11SamplerState* fallbackSampler,
    bool useCurrentFrame,
    bool& skyViewReady
) const
{
    skyViewReady = false;

    if (!context)
    {
        return false;
    }

    // ==========================
    // Aerial Perspective Availability
    // ==========================

    const bool ready =
        useCurrentFrame &&
        m_aerialPerspectiveLUTGenerated &&
        m_aerialPerspectiveScattering.srv.Get() != nullptr &&
        m_aerialPerspectiveTransmittance.srv.Get() != nullptr &&
        m_aerialPerspectiveLUTSampler.Get() != nullptr;

    // ==========================
    // Bind Aerial Perspective LUT
    // ==========================

    ID3D11ShaderResourceView* srvs[2] =
    {
        ready
            ? m_aerialPerspectiveScattering.srv.Get()
            : nullptr,

        ready
            ? m_aerialPerspectiveTransmittance.srv.Get()
            : nullptr
    };

    context->PSSetShaderResources(
        10,
        2,
        srvs
    );

    ID3D11SamplerState* sampler =
        ready
        ? m_aerialPerspectiveLUTSampler.Get()
        : fallbackSampler;

    context->PSSetSamplers(
        10,
        1,
        &sampler
    );

    // ==========================
    // Sky View LUT Availability
    // ==========================

    skyViewReady =
        ready &&
        m_skyViewLUTGenerated &&
        m_skyViewLUTSRV.Get() != nullptr &&
        m_skyViewLUTSampler.Get() != nullptr;

    // ==========================
    // Bind Sky View LUT
    // ==========================

    ID3D11ShaderResourceView* skyViewSRV =
        skyViewReady
        ? m_skyViewLUTSRV.Get()
        : nullptr;

    ID3D11SamplerState* skyViewSampler =
        skyViewReady
        ? m_skyViewLUTSampler.Get()
        : fallbackSampler;

    context->PSSetShaderResources(
        8,
        1,
        &skyViewSRV
    );

    context->PSSetSamplers(
        8,
        1,
        &skyViewSampler
    );

    return ready;
}

// ==========================
// Unbind Aerial Perspective for Scene
// ==========================

void AtmosphereRenderer::UnbindAerialPerspectiveForScene(
    ID3D11DeviceContext* context
) const
{
    if (!context)
    {
        return;
    }

    ID3D11ShaderResourceView* nullSRVs[2] =
    {
        nullptr,
        nullptr
    };

    context->PSSetShaderResources(
        10,
        2,
        nullSRVs
    );

    ID3D11SamplerState* nullSampler = nullptr;

    context->PSSetSamplers(
        10,
        1,
        &nullSampler
    );

    // ==========================
    // Unbind Sky View LUT
    // ==========================

    ID3D11ShaderResourceView* nullSkyViewSRV =
        nullptr;

    context->PSSetShaderResources(
        8,
        1,
        &nullSkyViewSRV
    );

    ID3D11SamplerState* nullSkyViewSampler =
        nullptr;

    context->PSSetSamplers(
        8,
        1,
        &nullSkyViewSampler
    );
}