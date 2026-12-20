#include "pch.h"
#include "ThrusterEffect.h"

#include <d3dcompiler.h>
#include <WICTextureLoader.h>

#pragma comment(lib, "d3dcompiler.lib")

using namespace DirectX;
using namespace DirectX::SimpleMath;


bool ThrusterEffect::Initialize(
    ID3D11Device* device,
    const wchar_t* texturePath
)
{
    if (!device)
    {
        return false;
    }


    // =========================
    // Vertex Shader Compile
    // =========================

    Microsoft::WRL::ComPtr<ID3DBlob>
        errorBlob;

    Microsoft::WRL::ComPtr<ID3DBlob>
        vsBlob;

    HRESULT hr =
        D3DReadFileToBlob(
            L"Assets/Shaders/ThrusterVS.cso",
            vsBlob.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "Thruster VS Load Failed!\n"
        );

        return false;
    }

    // =========================
    // Pixel Shader Compile
    // =========================

    Microsoft::WRL::ComPtr<ID3DBlob>
        psBlob;

    hr =
        D3DReadFileToBlob(
            L"Assets/Shaders/ThrusterPS.cso",
            psBlob.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "Thruster PS Load Failed!\n"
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
    // Quad Vertex
    // =========================

    Vertex vertices[] =
    {
        {
            Vector3(-0.5f,  0.5f, 0.0f),
            Vector2(0.0f, 1.0f)
        },

        {
            Vector3(0.5f,  0.5f, 0.0f),
            Vector2(1.0f, 1.0f)
        },

        {
            Vector3(0.5f, -0.5f, 0.0f),
            Vector2(1.0f, 0.0f)
        },

        {
            Vector3(-0.5f, -0.5f, 0.0f),
            Vector2(0.0f, 0.0f)
        }
    };


    unsigned int indices[] =
    {
        0, 1, 2,
        0, 2, 3
    };


    // =========================
    // Vertex Buffer
    // =========================

    D3D11_BUFFER_DESC vbDesc{};

    vbDesc.Usage =
        D3D11_USAGE_DEFAULT;

    vbDesc.ByteWidth =
        sizeof(vertices);

    vbDesc.BindFlags =
        D3D11_BIND_VERTEX_BUFFER;


    D3D11_SUBRESOURCE_DATA
        vbData{};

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


    // =========================
    // Index Buffer
    // =========================

    D3D11_BUFFER_DESC ibDesc{};

    ibDesc.Usage =
        D3D11_USAGE_DEFAULT;

    ibDesc.ByteWidth =
        sizeof(indices);

    ibDesc.BindFlags =
        D3D11_BIND_INDEX_BUFFER;


    D3D11_SUBRESOURCE_DATA
        ibData{};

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
    // Matrix Constant Buffer
    // =========================

    D3D11_BUFFER_DESC
        matrixDesc{};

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


    // =========================
    // Effect Constant Buffer
    // =========================

    D3D11_BUFFER_DESC
        effectDesc{};

    effectDesc.Usage =
        D3D11_USAGE_DEFAULT;

    effectDesc.ByteWidth =
        sizeof(EffectBuffer);

    effectDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;


    hr =
        device->CreateBuffer(
            &effectDesc,
            nullptr,
            m_effectBuffer.GetAddressOf()
        );

    if (FAILED(hr))
    {
        return false;
    }


    // =========================
    // Texture
    // =========================

    hr =
        DirectX::CreateWICTextureFromFile(
            device,
            texturePath,
            nullptr,
            m_texture.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "Thruster Texture Load Failed!\n"
        );

        return false;
    }


    OutputDebugStringA(
        "ThrusterEffect Initialize Success!\n"
    );

    return true;
}


void ThrusterEffect::Draw(
    ID3D11DeviceContext* context,
    const Vector3& position,
    const Vector3& cameraPosition,
    const Matrix& view,
    const Matrix& projection,
    const Vector2& size,
    float alpha,
    DirectX::CommonStates* states
)
{
    if (!context ||
        !states ||
        !m_texture)
    {
        return;
    }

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
        world,
        view,
        projection,
        alpha,
        states
    );
}


void ThrusterEffect::DrawDirectional(
    ID3D11DeviceContext* context,
    const Vector3& position,
    const Vector3& direction,
    const Vector3& cameraPosition,
    const Matrix& view,
    const Matrix& projection,
    const Vector2& size,
    float alpha,
    DirectX::CommonStates* states
)
{
    if (!context || !states || !m_texture)
    {
        return;
    }

    // 噴射方向
    Vector3 forward = direction;

    if (forward.LengthSquared() < 0.0001f)
    {
        return;
    }

    forward.Normalize();

    // カメラ方向を噴射方向と直交する平面へ投影
    Vector3 toCamera = cameraPosition - position;

    toCamera -=
        forward * toCamera.Dot(forward);

    // カメラが噴射方向の延長線上にある場合
    if (toCamera.LengthSquared() < 0.0001f)
    {
        toCamera =
            (std::abs(forward.y) < 0.95f)
            ? Vector3::Up
            : Vector3::Right;
    }

    Vector3 right = toCamera.Cross(forward);
    right.Normalize();

    Vector3 side = forward.Cross(right);
    side.Normalize();

    // 3枚の平面を噴射軸の周囲に配置
    constexpr int planeCount = 15;

    for (int i = 0; i < planeCount; ++i)
    {
        const float angle =
            DirectX::XM_PI / 3.0f * i;

        const float c = std::cos(angle);
        const float s = std::sin(angle);

        Vector3 planeRight =
            right * c + side * s;

        Vector3 planeNormal =
            forward.Cross(planeRight);

        Matrix orientation(
            planeRight.x, planeRight.y, planeRight.z, 0.0f,
            forward.x, forward.y, forward.z, 0.0f,
            planeNormal.x, planeNormal.y, planeNormal.z, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        );

        Matrix world =
            Matrix::CreateScale(
                size.x,
                size.y,
                1.0f
            )
            * orientation
            * Matrix::CreateTranslation(position);

        // 重なりによる明るさの増えすぎを抑える
        const float layerAlpha =
            alpha * ((i == 0) ? 0.65f : 0.38f);

        DrawInternal(
            context,
            world,
            view,
            projection,
            layerAlpha,
            states
        );
    }
}


void ThrusterEffect::DrawInternal(
    ID3D11DeviceContext* context,
    const Matrix& world,
    const Matrix& view,
    const Matrix& projection,
    float alpha,
    DirectX::CommonStates* states
)
{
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


    EffectBuffer effectData{};

    effectData.alpha =
        std::clamp(
            alpha,
            0.0f,
            1.0f
        );

    context->UpdateSubresource(
        m_effectBuffer.Get(),
        0,
        nullptr,
        &effectData,
        0,
        0
    );

    ID3D11Buffer* effectCB =
        m_effectBuffer.Get();

    context->PSSetConstantBuffers(
        0,
        1,
        &effectCB
    );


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


    ID3D11ShaderResourceView* texture =
        m_texture.Get();

    context->PSSetShaderResources(
        0,
        1,
        &texture
    );

    ID3D11SamplerState* sampler =
        states->LinearClamp();

    context->PSSetSamplers(
        0,
        1,
        &sampler
    );


    float blendFactor[4] =
    {
        0.0f,
        0.0f,
        0.0f,
        0.0f
    };

    context->OMSetBlendState(
        states->NonPremultiplied(),
        blendFactor,
        0xFFFFFFFF
    );

    context->OMSetDepthStencilState(
        states->DepthRead(),
        0
    );

    context->RSSetState(
        states->CullNone()
    );


    context->DrawIndexed(
        6,
        0,
        0
    );


    context->OMSetBlendState(
        states->Opaque(),
        blendFactor,
        0xFFFFFFFF
    );

    context->OMSetDepthStencilState(
        states->DepthDefault(),
        0
    );
}