#include "pch.h"
#include "ModelRenderer.h"
#include "../Shadow/ShadowMap.h"

#include <d3dcompiler.h>

#pragma comment(lib, "d3dcompiler.lib")

bool ModelRenderer::Initialize(
    ID3D11Device* device
)
{
    if (!device)
    {
        return false;
    }

    // ==========================
    // Matrix ConstantBuffer
    // ==========================

    D3D11_BUFFER_DESC matrixDesc{};
    matrixDesc.Usage =
        D3D11_USAGE_DEFAULT;

    matrixDesc.ByteWidth =
        sizeof(MatrixBuffer);

    matrixDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;

    matrixDesc.CPUAccessFlags = 0;

    HRESULT hr =
        device->CreateBuffer(
            &matrixDesc,
            nullptr,
            m_matrixBuffer.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "ModelRenderer MatrixBuffer Create Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "ModelRenderer MatrixBuffer Create Success!\n"
    );


    // ==========================
    // Material ConstantBuffer
    // ==========================

    D3D11_BUFFER_DESC materialDesc{};
    materialDesc.Usage =
        D3D11_USAGE_DEFAULT;

    materialDesc.ByteWidth =
        sizeof(MaterialBuffer);

    materialDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;

    materialDesc.CPUAccessFlags = 0;

    hr = device->CreateBuffer(
        &materialDesc,
        nullptr,
        m_materialBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "ModelRenderer MaterialBuffer Create Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "ModelRenderer MaterialBuffer Create Success!\n"
    );

    // ==========================
    // Light ConstantBuffer
    // ==========================

    D3D11_BUFFER_DESC lightDesc{};

    lightDesc.Usage =
        D3D11_USAGE_DEFAULT;

    lightDesc.ByteWidth =
        sizeof(LightBuffer);

    lightDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;

    lightDesc.CPUAccessFlags =
        0;

    hr =
        device->CreateBuffer(
            &lightDesc,
            nullptr,
            m_lightBuffer.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "ModelRenderer LightBuffer Create Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "ModelRenderer LightBuffer Create Success!\n"
    );

    // ==========================
    // Camera ConstantBuffer
    // ==========================

    D3D11_BUFFER_DESC cameraDesc{};

    cameraDesc.Usage =
        D3D11_USAGE_DEFAULT;

    cameraDesc.ByteWidth =
        sizeof(CameraBuffer);

    cameraDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;

    cameraDesc.CPUAccessFlags =
        0;

    hr =
        device->CreateBuffer(
            &cameraDesc,
            nullptr,
            m_cameraBuffer.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "ModelRenderer CameraBuffer Create Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "ModelRenderer CameraBuffer Create Success!\n"
    );


    // ==========================
    // Terrain Motion ConstantBuffer
    // ==========================

    D3D11_BUFFER_DESC motionDesc{};

    motionDesc.Usage =
        D3D11_USAGE_DEFAULT;

    motionDesc.ByteWidth =
        sizeof(TerrainMotionBuffer);

    motionDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;

    hr = device->CreateBuffer(
        &motionDesc,
        nullptr,
        m_terrainMotionBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[TerrainMotion] Buffer Create Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "[TerrainMotion] Buffer Create Success!\n"
    );


    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;

    HRESULT hrVS =
        D3DReadFileToBlob(
            L"Assets/Shaders/ModelVS.cso",
            vsBlob.GetAddressOf()
        );

    if (FAILED(hrVS))
    {
        OutputDebugStringA(
            "ModelRenderer Vertex Shader Load Failed!\n"
        );

        return false;
    }

    Microsoft::WRL::ComPtr<ID3DBlob> psBlob;

    HRESULT hrPS =
        D3DReadFileToBlob(
            L"Assets/Shaders/ModelPS.cso",
            psBlob.GetAddressOf()
        );

    if (FAILED(hrPS))
    {
        OutputDebugStringA(
            "ModelRenderer Pixel Shader Load Failed!\n"
        );

        return false;
    }

    HRESULT hrCreateVS =
        device->CreateVertexShader(
            vsBlob->GetBufferPointer(),
            vsBlob->GetBufferSize(),
            nullptr,
            m_vertexShader.GetAddressOf()
        );

    if (FAILED(hrCreateVS))
    {
        OutputDebugStringA(
            "ModelRenderer Create Vertex Shader Failed!\n"
        );

        return false;
    }

    HRESULT hrCreatePS =
        device->CreatePixelShader(
            psBlob->GetBufferPointer(),
            psBlob->GetBufferSize(),
            nullptr,
            m_pixelShader.GetAddressOf()
        );

    if (FAILED(hrCreatePS))
    {
        OutputDebugStringA(
            "ModelRenderer Create Pixel Shader Failed!\n"
        );

        return false;
    }

    D3D11_INPUT_ELEMENT_DESC inputDesc[] =
    {
        {
            "POSITION",
            0,
            DXGI_FORMAT_R32G32B32_FLOAT,
            0,
            0,
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        },

        {
            "NORMAL",
            0,
            DXGI_FORMAT_R32G32B32_FLOAT,
            0,
            12,
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        },

        {
            "TEXCOORD",
            0,
            DXGI_FORMAT_R32G32_FLOAT,
            0,
            24,
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        }
    };

    HRESULT hrLayout =
        device->CreateInputLayout(
            inputDesc,
            3,
            vsBlob->GetBufferPointer(),
            vsBlob->GetBufferSize(),
            m_inputLayout.GetAddressOf()
        );

    if (FAILED(hrLayout))
    {
        OutputDebugStringA(
            "ModelRenderer Create InputLayout Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "ModelRenderer Shader Initialize Success!\n"
    );

    // =========================
    // Shadow Depth Vertex Shader
    // =========================

    Microsoft::WRL::ComPtr<ID3DBlob>
        shadowDepthBlob;

    HRESULT hrShadowDepth = D3DReadFileToBlob(
        L"Assets/Shaders/ShadowDepthVS.cso",
        shadowDepthBlob.GetAddressOf()
    );

    if (FAILED(hrShadowDepth))
    {
        OutputDebugStringA(
            "[ShadowDepth] VS Load Failed!\n"
        );

        return false;
    }

    hrShadowDepth = device->CreateVertexShader(
        shadowDepthBlob->GetBufferPointer(),
        shadowDepthBlob->GetBufferSize(),
        nullptr,
        m_shadowDepthVS.GetAddressOf()
    );

    if (FAILED(hrShadowDepth))
    {
        OutputDebugStringA(
            "[ShadowDepth] VS Create Failed!\n"
        );

        return false;
    }

    // =========================
    // Shadow Depth Input Layout
    // =========================

    D3D11_INPUT_ELEMENT_DESC shadowInputDesc[] =
    {
        {
            "POSITION",
            0,
            DXGI_FORMAT_R32G32B32_FLOAT,
            0,
            0,
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        }
    };

    hrShadowDepth = device->CreateInputLayout(
        shadowInputDesc,
        1,
        shadowDepthBlob->GetBufferPointer(),
        shadowDepthBlob->GetBufferSize(),
        m_shadowDepthInputLayout.GetAddressOf()
    );

    if (FAILED(hrShadowDepth))
    {
        OutputDebugStringA(
            "[ShadowDepth] Input Layout Create Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "[ShadowDepth] Initialize Success!\n"
    );

    // =========================
    // Shadow Constant Buffer
    // =========================

    D3D11_BUFFER_DESC shadowDesc{};

    shadowDesc.Usage =
        D3D11_USAGE_DEFAULT;

    shadowDesc.ByteWidth =
        sizeof(ShadowBuffer);

    shadowDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;

    HRESULT hrShadowCB = device->CreateBuffer(
        &shadowDesc,
        nullptr,
        m_shadowBuffer.GetAddressOf()
    );

    if (FAILED(hrShadowCB))
    {
        OutputDebugStringA(
            "[Shadow] Buffer Create Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "[Shadow] Buffer Create Success!\n"
    );

    // =========================
// Fallback Shadow Sampler
// =========================

    D3D11_SAMPLER_DESC fallbackSamplerDesc{};

    fallbackSamplerDesc.Filter =
        D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;

    fallbackSamplerDesc.AddressU =
        D3D11_TEXTURE_ADDRESS_BORDER;

    fallbackSamplerDesc.AddressV =
        D3D11_TEXTURE_ADDRESS_BORDER;

    fallbackSamplerDesc.AddressW =
        D3D11_TEXTURE_ADDRESS_BORDER;

    fallbackSamplerDesc.ComparisonFunc =
        D3D11_COMPARISON_LESS_EQUAL;

    fallbackSamplerDesc.MaxAnisotropy = 1;

    fallbackSamplerDesc.BorderColor[0] = 1.0f;
    fallbackSamplerDesc.BorderColor[1] = 1.0f;
    fallbackSamplerDesc.BorderColor[2] = 1.0f;
    fallbackSamplerDesc.BorderColor[3] = 1.0f;

    fallbackSamplerDesc.MinLOD = 0.0f;
    fallbackSamplerDesc.MaxLOD = 0.0f;

    HRESULT hrFallbackSampler =
        device->CreateSamplerState(
            &fallbackSamplerDesc,
            m_fallbackShadowSampler.GetAddressOf()
        );

    if (FAILED(hrFallbackSampler))
    {
        OutputDebugStringA(
            "[Shadow] Fallback Sampler Create Failed!\n"
        );

        return false;
    }

    OutputDebugStringA(
        "[Shadow] Fallback Sampler Create Success!\n"
    );

    return true;
}

void ModelRenderer::Draw(
    ID3D11DeviceContext* context,
    const Model& model,
    const DirectX::SimpleMath::Matrix& world,
    const DirectX::SimpleMath::Matrix& view,
    const DirectX::SimpleMath::Matrix& projection,
    ID3D11SamplerState* sampler,
    float brightness,
    bool useLighting,
    bool terrainMode,
    ID3D11ShaderResourceView* terrainRockTexture,
    float terrainRockScale,
    ID3D11ShaderResourceView* terrainGroundTexture,
    float terrainGroundScale
)
{
    if (!context || !sampler)
    {
        return;
    }


    // =========================
    // Terrain Motion MRT
    // =========================

    // 現在の描画先と深度バッファを保持
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>
        previousRTV;

    Microsoft::WRL::ComPtr<ID3D11DepthStencilView>
        previousDSV;

    Microsoft::WRL::ComPtr<ID3D11BlendState>
        previousBlendState;

    float previousBlendFactor[4] = {};
    UINT previousSampleMask = 0;

    const bool useMotionMRT =
        m_terrainMotionRTV != nullptr;

    if (useMotionMRT)
    {
        context->OMGetRenderTargets(
            1,
            previousRTV.GetAddressOf(),
            previousDSV.GetAddressOf()
        );

        ID3D11RenderTargetView* renderTargets[2] =
        {
            previousRTV.Get(),
            m_terrainMotionRTV
        };

        context->OMSetRenderTargets(
            2,
            renderTargets,
            previousDSV.Get()
        );

        // 現在のBlendStateを保存
        context->OMGetBlendState(
            previousBlendState.GetAddressOf(),
            previousBlendFactor,
            &previousSampleMask
        );

        // Motion Vectorを透過合成せずに書き込む
        context->OMSetBlendState(
            nullptr,
            nullptr,
            0xFFFFFFFF
        );
    }


    // -------------------------
    // InputAssembler
    // -------------------------

    UINT stride = sizeof(ModelVertex);
    UINT offset = 0;

    ID3D11Buffer* vertexBuffer =
        model.GetVertexBuffer();

    context->IASetVertexBuffers(
        0,
        1,
        &vertexBuffer,
        &stride,
        &offset
    );

    context->IASetIndexBuffer(
        model.GetIndexBuffer(),
        DXGI_FORMAT_R32_UINT,
        0
    );

    context->IASetInputLayout(
        m_inputLayout.Get()
    );

    context->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );


    // -------------------------
    // Shader
    // -------------------------

    context->VSSetShader(
        m_vertexShader.Get(),
        nullptr,
        0
    );

    context->PSSetShader(
        m_pixelShader.Get(),
        nullptr,
        0
    );


    // -------------------------
    // MatrixBuffer
    // -------------------------

    MatrixBuffer matrixData{};

    matrixData.world =
        world.Transpose();

    matrixData.view =
        view.Transpose();

    matrixData.projection =
        projection.Transpose();

    context->UpdateSubresource(
        m_matrixBuffer.Get(),
        0,
        nullptr,
        &matrixData,
        0,
        0
    );

    ID3D11Buffer* matrixCB =
        m_matrixBuffer.Get();

    context->VSSetConstantBuffers(
        0,
        1,
        &matrixCB
    );

    // -------------------------
    // LightBuffer
    // -------------------------

    LightBuffer lightData{};

    lightData.lightDirection =
        m_lightDirection;

    lightData.lightIntensity =
        m_lightIntensity;

    lightData.lightColor =
        m_lightColor;

    lightData.ambientStrength =
        m_ambientStrength;

    context->UpdateSubresource(
        m_lightBuffer.Get(),
        0,
        nullptr,
        &lightData,
        0,
        0
    );

    ID3D11Buffer* lightCB =
        m_lightBuffer.Get();

    context->PSSetConstantBuffers(
        2,
        1,
        &lightCB
    );

    // -------------------------
    // CameraBuffer
    // -------------------------

    CameraBuffer cameraData{};

    cameraData.cameraPosition =
        m_cameraPosition;

    // ==========================
    // Aerial Perspective
    // ==========================

    cameraData.aerialPerspectiveStrength =
        m_aerialPerspectiveStrength;

    cameraData.aerialPerspectiveViewport =
        m_aerialPerspectiveViewport;

    cameraData.aerialPerspectiveParameters =
        m_aerialPerspectiveParameters;

    cameraData.skyViewSceneParameters =
        m_skyViewSceneParameters;

    cameraData.skyViewMappingParameters =
        m_skyViewMappingParameters;

    context->UpdateSubresource(
        m_cameraBuffer.Get(),
        0,
        nullptr,
        &cameraData,
        0,
        0
    );

    ID3D11Buffer* cameraCB =
        m_cameraBuffer.Get();

    context->PSSetConstantBuffers(
        3,
        1,
        &cameraCB
    );


    // =========================
    // Terrain Motion Buffer
    // =========================

    if (terrainMode)
    {
        context->UpdateSubresource(
            m_terrainMotionBuffer.Get(),
            0,
            nullptr,
            &m_terrainMotionData,
            0,
            0
        );

        ID3D11Buffer* motionCB =
            m_terrainMotionBuffer.Get();

        context->PSSetConstantBuffers(
            4,
            1,
            &motionCB
        );
    }

    // =========================
    // Shadow Mapping
    // =========================

    ShadowBuffer shadowData{};

    shadowData.filterSettings =
        m_shadowFilterSettings;

    ID3D11ShaderResourceView* shadowSRV =
        nullptr;

    ID3D11SamplerState* shadowSampler =
        m_fallbackShadowSampler.Get();

    if (m_shadowMap &&
        m_shadowMap->GetSRV() &&
        m_shadowMap->GetSampler() &&
        m_shadowMap->HasCascadeFrusta() &&
        m_shadowMap->HasCascadeLightMatrices() &&
        m_shadowMap->GetCascadeCount() > 0 &&
        m_shadowMap->GetCascadeCount()
        <= ShadowBuffer::MaxCascades)
    {
        const auto& matrices =
            m_shadowMap->GetCascadeLightMatrices();

        const auto& frusta =
            m_shadowMap->GetCascadeFrusta();

        const UINT cascadeCount =
            m_shadowMap->GetCascadeCount();

        shadowData.cascadeCount =
            static_cast<int>(cascadeCount);

        for (UINT i = 0; i < cascadeCount; ++i)
        {
            shadowData.lightViewProjection[i] =
                matrices[i].viewProjection.Transpose();

            shadowData.cascadeFarDepths[i] =
                frusta[i].farDepth;

            shadowData.cascadeNormalBiases[i] =
                matrices[i].texelWorldSize
                * m_shadowNormalBiasScale;

            shadowData.cascadeBlendStarts[i] =
                frusta[i].blendStartDepth;
        }

        // Shadow Distance Fade
        shadowData.distanceFadeEnd =
            frusta[cascadeCount - 1].farDepth;

        shadowData.distanceFadeStart =
            shadowData.distanceFadeEnd
            * (1.0f - m_shadowDistanceFadeRatio);

        shadowData.receiverBias =
            m_shadowReceiverBias;

        shadowData.shadowEnabled = 1;

        shadowData.debugMode =
            m_shadowDebugMode;

        shadowSRV =
            m_shadowMap->GetSRV();

        shadowSampler =
            m_shadowMap->GetSampler();
    }

    context->UpdateSubresource(
        m_shadowBuffer.Get(),
        0,
        nullptr,
        &shadowData,
        0,
        0
    );

    // Shadow Constant Buffer (b5)
    ID3D11Buffer* shadowCB =
        m_shadowBuffer.Get();

    context->PSSetConstantBuffers(
        5,
        1,
        &shadowCB
    );

    // Shadow Texture (t3)
    context->PSSetShaderResources(
        3,
        1,
        &shadowSRV
    );

    // Comparison Sampler (s1)
    context->PSSetSamplers(
        1,
        1,
        &shadowSampler
    );

    // -------------------------
    // Texture / Sampler
    // -------------------------

    ID3D11ShaderResourceView* texture =
        model.GetTexture();

    context->PSSetShaderResources(
        0,
        1,
        &texture
    );

    // =========================
    // Terrain Rock Texture (t1)
    // =========================

    ID3D11ShaderResourceView* rockTexture =
        terrainMode ? terrainRockTexture : nullptr;

    context->PSSetShaderResources(
        1,
        1,
        &rockTexture
    );

    // =========================
    // Terrain Ground Texture (t2)
    // =========================

    ID3D11ShaderResourceView* groundTexture =
        terrainMode ? terrainGroundTexture : nullptr;

    context->PSSetShaderResources(
        2,
        1,
        &groundTexture
    );

    context->PSSetSamplers(
        0,
        1,
        &sampler
    );


    // -------------------------
    // SubMesh
    // -------------------------

    const auto& subMeshes =
        model.GetSubMeshes();

    const auto& materials =
        model.GetMaterials();

    for (const auto& subMesh : subMeshes)
    {
        const auto& material =
            materials[subMesh.materialIndex];

        MaterialBuffer materialData{};

        materialData.diffuseColor =
            material.diffuseColor;

        materialData.useTexture =
            material.useTexture ? 1 : 0;

        materialData.useLighting =
            useLighting ? 1 : 0;

        materialData.brightness =
            brightness;

        materialData.terrainMode =
            terrainMode ? 1 : 0;

        materialData.metallic =
            material.metallic;

        materialData.roughness =
            material.roughness;

        // Terrain Appearance
        materialData.terrainGroundColor =
            m_terrainGroundColor;

        materialData.terrainRockColor =
            m_terrainRockColor;

        materialData.useTerrainRockTexture =
            (terrainMode && terrainRockTexture) ? 1 : 0;

        materialData.terrainRockScale =
            terrainRockScale;

        materialData.useTerrainGroundTexture =
            (terrainMode && terrainGroundTexture) ? 1 : 0;

        materialData.terrainGroundScale =
            terrainGroundScale;

        context->UpdateSubresource(
            m_materialBuffer.Get(),
            0,
            nullptr,
            &materialData,
            0,
            0
        );

        ID3D11Buffer* materialCB =
            m_materialBuffer.Get();

        context->PSSetConstantBuffers(
            1,
            1,
            &materialCB
        );

        context->DrawIndexed(
            subMesh.indexCount,
            subMesh.indexStart,
            0
        );
    }


    // =========================
    // Restore Render Target
    // =========================

    if (useMotionMRT)
    {
        ID3D11RenderTargetView* rtv =
            previousRTV.Get();

        context->OMSetRenderTargets(
            1,
            &rtv,
            previousDSV.Get()
        );

        context->OMSetBlendState(
            previousBlendState.Get(),
            previousBlendFactor,
            previousSampleMask
        );
    }

}

void ModelRenderer::DrawDepth(
    ID3D11DeviceContext* context,
    const Model& model,
    const DirectX::SimpleMath::Matrix& world,
    const DirectX::SimpleMath::Matrix& lightView,
    const DirectX::SimpleMath::Matrix& lightProjection
)
{
    if (!context ||
        !m_shadowDepthVS ||
        !m_shadowDepthInputLayout ||
        !m_matrixBuffer ||
        !model.GetVertexBuffer() ||
        !model.GetIndexBuffer())
    {
        return;
    }

    // =========================
    // Input Assembler
    // =========================

    UINT stride = sizeof(ModelVertex);
    UINT offset = 0;

    ID3D11Buffer* vertexBuffer =
        model.GetVertexBuffer();

    context->IASetVertexBuffers(
        0,
        1,
        &vertexBuffer,
        &stride,
        &offset
    );

    context->IASetIndexBuffer(
        model.GetIndexBuffer(),
        DXGI_FORMAT_R32_UINT,
        0
    );

    context->IASetInputLayout(
        m_shadowDepthInputLayout.Get()
    );

    context->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );

    // =========================
    // Shader
    // =========================

    context->VSSetShader(
        m_shadowDepthVS.Get(),
        nullptr,
        0
    );

    // 深度だけを書き込む
    context->PSSetShader(
        nullptr,
        nullptr,
        0
    );

    // =========================
    // Matrix Constant Buffer
    // =========================

    MatrixBuffer matrixData{};

    matrixData.world =
        world.Transpose();

    matrixData.view =
        lightView.Transpose();

    matrixData.projection =
        lightProjection.Transpose();

    context->UpdateSubresource(
        m_matrixBuffer.Get(),
        0,
        nullptr,
        &matrixData,
        0,
        0
    );

    ID3D11Buffer* matrixCB =
        m_matrixBuffer.Get();

    context->VSSetConstantBuffers(
        0,
        1,
        &matrixCB
    );

    // =========================
    // Draw SubMeshes
    // =========================

    for (const auto& subMesh :
        model.GetSubMeshes())
    {
        context->DrawIndexed(
            subMesh.indexCount,
            subMesh.indexStart,
            0
        );
    }
}