#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <CommonStates.h>
#include <SimpleMath.h>
#include <vector>

class AtmosphereRenderer
{
public:

    bool Initialize(ID3D11Device* device);

    void Draw(
        ID3D11DeviceContext* context,
        const DirectX::CommonStates* states,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        const DirectX::SimpleMath::Vector3& cameraPosition,
        bool drawSky = true
    );

    void Release();

    // ==========================
    // Aerial Perspective for Scene Rendering
    // ==========================

    bool BindAerialPerspectiveForScene(
        ID3D11DeviceContext* context,
        ID3D11SamplerState* fallbackSampler,
        bool useCurrentFrame,
        bool& skyViewReady
    ) const;

    void UnbindAerialPerspectiveForScene(
        ID3D11DeviceContext* context
    ) const;

    bool IsInitialized() const
    {
        return m_vertexShader.Get() != nullptr &&
            m_pixelShader.Get() != nullptr &&
            m_constantBuffer.Get() != nullptr;
    }

private:

    Microsoft::WRL::ComPtr<ID3D11VertexShader>
        m_vertexShader;

    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_pixelShader;

    // =========================
    // Constant Buffer
    // =========================

    struct alignas(16) AtmosphereConstants
    {
        DirectX::XMFLOAT4X4 inverseViewProjection;

        DirectX::XMFLOAT4 cameraPosition;

        // x : World Unit Km
        // y : Reference Level
        // z : Bottom Radius Km
        // w : Top Radius Km
        DirectX::XMFLOAT4 atmosphereParameters;

        // x : Rayleigh Scale Height Km
        // y : Mie Scale Height Km
        // z : Ozone Center Height Km
        // w : Ozone Half Width Km
        DirectX::XMFLOAT4 densityParameters;

        // xyz : Rayleigh Scattering RGB
        // w   : Mie Extinction
        DirectX::XMFLOAT4 extinctionParameters;

        // xyz : Sun Direction
        // w   : Sun Intensity
        DirectX::XMFLOAT4 sunParameters;

        // x : Mie Scattering
        // y : Mie Phase G
        // z : Sun Angular Radius Deg
        // w : Sun Disk Radiance
        DirectX::XMFLOAT4 scatteringParameters;

        // xyz : Ozone Absorption RGB
        // w   : Ozone Strength
        DirectX::XMFLOAT4 ozoneParameters;

        // x : Transmittance LUT Width
        // y : Transmittance LUT Height
        // z : Transmittance LUT Ready
        // w : Transmittance LUT Sample Count
        DirectX::XMFLOAT4 transmittanceLUTParameters;

        // x : Sky View LUT Width
        // y : Sky View LUT Height
        // z : Sky View LUT Ready
        // w : Sky View LUT Sample Count
        DirectX::XMFLOAT4 skyViewLUTParameters;

        // x : Multi Scattering LUT Width
        // y : Multi Scattering LUT Height
        // z : Multi Scattering LUT Ready
        // w : Multi Scattering Strength
        DirectX::XMFLOAT4 multiScatteringLUTParameters;

        // x : Direction Count
        // y : Ray Marching Sample Count
        // z : Reserved
        // w : Reserved
        DirectX::XMFLOAT4 multiScatteringSamplingParameters;

        // x : LUT Width
        // y : LUT Height
        // z : LUT Depth
        // w : Maximum Distance (km)
        DirectX::XMFLOAT4 aerialPerspectiveLUTParameters;

        // x : Ray Marching Sample Count
        // y : Aerial Perspective Strength
        // z : LUT Ready
        // w : Current Slice Index
        DirectX::XMFLOAT4 aerialPerspectiveSamplingParameters;
    };

    static_assert(
        sizeof(AtmosphereConstants) == 272,
        "Invalid AtmosphereConstants size."
        );

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_constantBuffer;

    // ==========================
    // GPU Profiling Functions
    // ==========================

    bool InitializeGPUProfiling(
        ID3D11Device* device
    );

    void CollectGPUProfiling(
        ID3D11DeviceContext* context
    );

    void ReleaseGPUProfiling();

    // ==========================
    // GPU Profiling Queries
    // ==========================

    Microsoft::WRL::ComPtr<ID3D11Query>
        m_timestampDisjointQuery;

    Microsoft::WRL::ComPtr<ID3D11Query>
        m_timestampStartQuery;

    Microsoft::WRL::ComPtr<ID3D11Query>
        m_timestampEndQuery;

    // ==========================
    // GPU Profiling State
    // ==========================

    bool m_gpuQueryPending = false;

    // ==========================
    // GPU Profiling Statistics
    // ==========================

    double m_gpuTimeSumMs = 0.0;

    double m_gpuTimeMaxMs = 0.0;

    int m_gpuTimeSampleCount = 0;

    // ==========================
    // Transmittance LUT Functions
    // ==========================

    bool InitializeTransmittanceLUT(
        ID3D11Device* device
    );

    void ReleaseTransmittanceLUT();

    bool GenerateTransmittanceLUT(
        ID3D11DeviceContext* context
    );

    // ==========================
    // Transmittance LUT Resources
    // ==========================

    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_transmittanceLUTPixelShader;

    Microsoft::WRL::ComPtr<ID3D11Texture2D>
        m_transmittanceLUTTexture;

    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>
        m_transmittanceLUTRTV;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_transmittanceLUTSRV;

    Microsoft::WRL::ComPtr<ID3D11SamplerState>
        m_transmittanceLUTSampler;

    // ==========================
    // Transmittance LUT State
    // ==========================

    bool m_transmittanceLUTGenerated = false;

    // ==========================
    // Sky View LUT Functions
    // ==========================

    bool InitializeSkyViewLUT(
        ID3D11Device* device
    );

    bool GenerateSkyViewLUT(
        ID3D11DeviceContext* context
    );

    void ReleaseSkyViewLUT();

    // ==========================
    // Sky View LUT Resources
    // ==========================

    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_skyViewLUTPixelShader;

    Microsoft::WRL::ComPtr<ID3D11Texture2D>
        m_skyViewLUTTexture;

    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>
        m_skyViewLUTRTV;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_skyViewLUTSRV;

    Microsoft::WRL::ComPtr<ID3D11SamplerState>
        m_skyViewLUTSampler;

    // ==========================
    // Sky View LUT State
    // ==========================

    bool m_skyViewLUTGenerated = false;

    // ==========================
    // Multi Scattering LUT Functions
    // ==========================

    bool InitializeMultiScatteringLUT(
        ID3D11Device* device
    );

    bool GenerateMultiScatteringLUT(
        ID3D11DeviceContext* context
    );

    void ReleaseMultiScatteringLUT();

    // ==========================
    // Multi Scattering LUT Resources
    // ==========================

    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_multiScatteringLUTPixelShader;

    Microsoft::WRL::ComPtr<ID3D11Texture2D>
        m_multiScatteringLUTTexture;

    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>
        m_multiScatteringLUTRTV;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_multiScatteringLUTSRV;

    Microsoft::WRL::ComPtr<ID3D11SamplerState>
        m_multiScatteringLUTSampler;

    // ==========================
    // Multi Scattering LUT State
    // ==========================

    bool m_multiScatteringLUTGenerated = false;

    // ==========================
    // Aerial Perspective Volume
    // ==========================

    struct AerialPerspectiveVolume
    {
        Microsoft::WRL::ComPtr<ID3D11Texture3D>
            texture;

        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
            srv;

        std::vector<
            Microsoft::WRL::ComPtr<ID3D11RenderTargetView>
        > sliceRTVs;
    };

    // ==========================
    // Aerial Perspective LUT Functions
    // ==========================

    bool InitializeAerialPerspectiveLUT(
        ID3D11Device* device
    );

    bool GenerateAerialPerspectiveLUT(
        ID3D11DeviceContext* context,
        const AtmosphereConstants& constants
    );

    void ReleaseAerialPerspectiveLUT();

    // ==========================
    // Aerial Perspective LUT Resources
    // ==========================

    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_aerialPerspectiveLUTPixelShader;

    AerialPerspectiveVolume
        m_aerialPerspectiveScattering;

    AerialPerspectiveVolume
        m_aerialPerspectiveTransmittance;

    Microsoft::WRL::ComPtr<ID3D11SamplerState>
        m_aerialPerspectiveLUTSampler;

    // ==========================
    // Aerial Perspective LUT State
    // ==========================

    bool m_aerialPerspectiveLUTGenerated = false;
};