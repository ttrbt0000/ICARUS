#include "pch.h"
#include "HeatDistortionEffect.h"

#include <d3dcompiler.h>
#include <WICTextureLoader.h>

#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX;
using namespace DirectX::SimpleMath;


bool HeatDistortionEffect::Initialize(
    ID3D11Device* device,
    const wchar_t* noiseTexturePath
)
{
    if (!device)
    {
        return false;
    }


    // =========================
    // Vertex Shader
    // =========================

    Microsoft::WRL::ComPtr<ID3DBlob>
        errorBlob;

    Microsoft::WRL::ComPtr<ID3DBlob>
        vsBlob;

    HRESULT hr =
        D3DReadFileToBlob(
            L"Assets/Shaders/HeatDistortionVS.cso",
            vsBlob.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "HeatDistortion VS Load Failed!\n"
        );

        return false;
    }


    // =========================
    // Pixel Shader
    // =========================

    Microsoft::WRL::ComPtr<ID3DBlob>
        psBlob;

    hr =
        D3DReadFileToBlob(
            L"Assets/Shaders/HeatDistortionPS.cso",
            psBlob.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "HeatDistortion PS Load Failed!\n"
        );

        return false;
    }


    // =========================
    // Shader Create
    // =========================

    hr =
        device->CreateVertexShader(
            vsBlob->GetBufferPointer(),
            vsBlob->GetBufferSize(),
            nullptr,
            m_vertexShader.GetAddressOf()
        );

    if (FAILED(hr))
    {
        return false;
    }


    hr =
        device->CreatePixelShader(
            psBlob->GetBufferPointer(),
            psBlob->GetBufferSize(),
            nullptr,
            m_pixelShader.GetAddressOf()
        );

    if (FAILED(hr))
    {
        return false;
    }


    // =========================
    // Input Layout
    // =========================

    D3D11_INPUT_ELEMENT_DESC
        inputDesc[] =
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
            "TEXCOORD",
            0,
            DXGI_FORMAT_R32G32_FLOAT,
            0,
            12,
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        }
    };


    hr =
        device->CreateInputLayout(
            inputDesc,
            2,
            vsBlob->GetBufferPointer(),
            vsBlob->GetBufferSize(),
            m_inputLayout.GetAddressOf()
        );

    if (FAILED(hr))
    {
        return false;
    }


    // =========================
    // Quad
    // =========================

    Vertex vertices[] =
    {
        {
            Vector3(-0.5f,  0.5f, 0.0f),
            Vector2(0.0f, 0.0f)
        },

        {
            Vector3(0.5f,  0.5f, 0.0f),
            Vector2(1.0f, 0.0f)
        },

        {
            Vector3(0.5f, -0.5f, 0.0f),
            Vector2(1.0f, 1.0f)
        },

        {
            Vector3(-0.5f, -0.5f, 0.0f),
            Vector2(0.0f, 1.0f)
        }
    };


    unsigned int indices[] =
    {
        0, 1, 2,
        0, 2, 3
    };


    // VertexBuffer
    D3D11_BUFFER_DESC vbDesc{};

    vbDesc.Usage =
        D3D11_USAGE_DEFAULT;

    vbDesc.ByteWidth =
        sizeof(vertices);

    vbDesc.BindFlags =
        D3D11_BIND_VERTEX_BUFFER;


    D3D11_SUBRESOURCE_DATA vbData{};

    vbData.pSysMem =
        vertices;


    hr =
        device->CreateBuffer(
            &vbDesc,
            &vbData,
            m_vertexBuffer.GetAddressOf()
        );

    if (FAILED(hr))
    {
        return false;
    }


    // IndexBuffer
    D3D11_BUFFER_DESC ibDesc{};

    ibDesc.Usage =
        D3D11_USAGE_DEFAULT;

    ibDesc.ByteWidth =
        sizeof(indices);

    ibDesc.BindFlags =
        D3D11_BIND_INDEX_BUFFER;


    D3D11_SUBRESOURCE_DATA ibData{};

    ibData.pSysMem =
        indices;


    hr =
        device->CreateBuffer(
            &ibDesc,
            &ibData,
            m_indexBuffer.GetAddressOf()
        );

    if (FAILED(hr))
    {
        return false;
    }


    // =========================
    // Constant Buffer
    // =========================

    D3D11_BUFFER_DESC matrixDesc{};

    matrixDesc.Usage =
        D3D11_USAGE_DEFAULT;

    matrixDesc.ByteWidth =
        sizeof(MatrixBuffer);

    matrixDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;


    hr =
        device->CreateBuffer(
            &matrixDesc,
            nullptr,
            m_matrixBuffer.GetAddressOf()
        );

    if (FAILED(hr))
    {
        return false;
    }


    D3D11_BUFFER_DESC distortionDesc{};

    distortionDesc.Usage =
        D3D11_USAGE_DEFAULT;

    distortionDesc.ByteWidth =
        sizeof(DistortionBuffer);

    distortionDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;


    hr =
        device->CreateBuffer(
            &distortionDesc,
            nullptr,
            m_distortionBuffer.GetAddressOf()
        );

    if (FAILED(hr))
    {
        return false;
    }


    // =========================
    // Noise Texture
    // =========================

    hr =
        DirectX::CreateWICTextureFromFile(
            device,
            noiseTexturePath,
            nullptr,
            m_noiseTexture.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "HeatDistortion Noise Texture Load Failed!\n"
        );

        return false;
    }


    OutputDebugStringA(
        "HeatDistortionEffect Initialize Success!\n"
    );

    return true;
}


void HeatDistortionEffect::Update(float dt)
{
    // ’á‘¬Žž 0.6”{ ` ‚‘¬Žž 3.0”{
    const float flowSpeed =
        0.6f + m_flowSpeedRatio * 2.4f;

    // ‹@‘Ì‘¬“x‚É‰ž‚¶‚ÄƒmƒCƒY‚ÌŽžŠÔ‚ði‚ß‚é
    m_time += dt * flowSpeed;

    if (m_time > 1000.0f)
    {
        m_time = 0.0f;
    }
}


void HeatDistortionEffect::Draw(
    ID3D11DeviceContext* context,
    ID3D11ShaderResourceView* sceneTexture,
    const Vector3& position,
    const Vector3& direction,
    const Vector3& cameraPosition,
    const Matrix& view,
    const Matrix& projection,
    const Vector2& size,
    float strength,
    DirectX::CommonStates* states
)
{
    if (!context ||
        !sceneTexture ||
        !states ||
        !m_noiseTexture)
    {
        return;
    }

    Vector3 forward =
        direction;

    forward.Normalize();

    Vector3 toCamera =
        cameraPosition - position;

    toCamera.Normalize();

    Vector3 right =
        toCamera.Cross(forward);

    if (right.LengthSquared() <
        0.0001f)
    {
        right =
            Vector3::Right;
    }

    right.Normalize();

    Vector3 up =
        forward.Cross(right);

    up.Normalize();

    Matrix orientation(
        right.x, right.y, right.z, 0.0f,
        forward.x, forward.y, forward.z, 0.0f,
        up.x, up.y, up.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    );

    Matrix world =
        Matrix::CreateScale(
            size.x,
            size.y,
            1.0f
        )
        * orientation
        * Matrix::CreateTranslation(
            position
        );

    DrawInternal(
        context,
        sceneTexture,
        world,
        view,
        projection,
        strength,
        states
    );
}


void HeatDistortionEffect::DrawBillboard(
    ID3D11DeviceContext* context,
    ID3D11ShaderResourceView* sceneTexture,
    const Vector3& position,
    const Vector3& cameraPosition,
    const Matrix& view,
    const Matrix& projection,
    const Vector2& size,
    float strength,
    DirectX::CommonStates* states
)
{
    if (!context ||
        !sceneTexture ||
        !states ||
        !m_noiseTexture)
    {
        return;
    }

    // ƒJƒƒ‰•ûŒü‚ðŒü‚­•½–Ê
    Matrix billboard =
        Matrix::CreateBillboard(
            position,
            cameraPosition,
            Vector3::Up
        );

    Matrix world =
        Matrix::CreateScale(
            size.x,
            size.y,
            1.0f
        )
        * billboard;

    DrawInternal(
        context,
        sceneTexture,
        world,
        view,
        projection,
        strength,
        states
    );
}


void HeatDistortionEffect::DrawInternal(
    ID3D11DeviceContext* context,
    ID3D11ShaderResourceView* sceneTexture,
    const Matrix& world,
    const Matrix& view,
    const Matrix& projection,
    float strength,
    DirectX::CommonStates* states
)
{
    // =========================
    // Matrix Buffer
    // =========================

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


    // =========================
    // Distortion Buffer
    // =========================

    DistortionBuffer distortionData{};

    distortionData.time =
        m_time;

    distortionData.strength =
        strength;

    distortionData.screenSize =
        m_screenSize;

    context->UpdateSubresource(
        m_distortionBuffer.Get(),
        0,
        nullptr,
        &distortionData,
        0,
        0
    );

    ID3D11Buffer* distortionCB =
        m_distortionBuffer.Get();

    context->PSSetConstantBuffers(
        0,
        1,
        &distortionCB
    );


    // =========================
    // IA
    // =========================

    UINT stride =
        sizeof(Vertex);

    UINT offset =
        0;

    ID3D11Buffer* vb =
        m_vertexBuffer.Get();

    context->IASetVertexBuffers(
        0,
        1,
        &vb,
        &stride,
        &offset
    );

    context->IASetIndexBuffer(
        m_indexBuffer.Get(),
        DXGI_FORMAT_R32_UINT,
        0
    );

    context->IASetInputLayout(
        m_inputLayout.Get()
    );

    context->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );


    // =========================
    // Shader
    // =========================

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


    // =========================
    // Textures
    // =========================

    ID3D11ShaderResourceView* srvs[] =
    {
        sceneTexture,
        m_noiseTexture.Get()
    };

    context->PSSetShaderResources(
        0,
        2,
        srvs
    );

    ID3D11SamplerState* sampler =
        states->LinearWrap();

    context->PSSetSamplers(
        0,
        1,
        &sampler
    );


    // =========================
    // Render State
    // =========================

    context->OMSetDepthStencilState(
        states->DepthRead(),
        0
    );

    context->RSSetState(
        states->CullNone()
    );

    float blendFactor[4] =
    {
        0.0f,
        0.0f,
        0.0f,
        0.0f
    };

    context->OMSetBlendState(
        states->Opaque(),
        blendFactor,
        0xFFFFFFFF
    );


    // =========================
    // Draw
    // =========================

    context->DrawIndexed(
        6,
        0,
        0
    );


    // =========================
    // Cleanup
    // =========================

    ID3D11ShaderResourceView*
        nullSRV[2] =
    {
        nullptr,
        nullptr
    };

    context->PSSetShaderResources(
        0,
        2,
        nullSRV
    );

    context->OMSetDepthStencilState(
        states->DepthDefault(),
        0
    );
}