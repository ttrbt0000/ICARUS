#pragma once

#include <d3d11.h>
#include <wrl/client.h>

#include <SimpleMath.h>
#include <CommonStates.h>

class HeatDistortionEffect
{
public:

    bool Initialize(
        ID3D11Device* device,
        const wchar_t* noiseTexturePath
    );

    void Update(float dt);

    void Draw(
        ID3D11DeviceContext* context,
        ID3D11ShaderResourceView* sceneTexture,
        const DirectX::SimpleMath::Vector3& position,
        const DirectX::SimpleMath::Vector3& direction,
        const DirectX::SimpleMath::Vector3& cameraPosition,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        const DirectX::SimpleMath::Vector2& size,
        float strength,
        DirectX::CommonStates* states
    );

    void DrawBillboard(
        ID3D11DeviceContext* context,
        ID3D11ShaderResourceView* sceneTexture,
        const DirectX::SimpleMath::Vector3& position,
        const DirectX::SimpleMath::Vector3& cameraPosition,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        const DirectX::SimpleMath::Vector2& size,
        float strength,
        DirectX::CommonStates* states
    );
    
    void SetScreenSize(
        float width,
        float height
    )
    {
        m_screenSize =
            DirectX::SimpleMath::Vector2(
                width,
                height
            );
    }

    void SetFlowSpeedRatio(float ratio)
    {
        m_flowSpeedRatio = ratio;
    }

private:

    struct Vertex
    {
        DirectX::SimpleMath::Vector3 position;
        DirectX::SimpleMath::Vector2 uv;
    };


    struct MatrixBuffer
    {
        DirectX::SimpleMath::Matrix world;
        DirectX::SimpleMath::Matrix view;
        DirectX::SimpleMath::Matrix projection;
    };


    struct DistortionBuffer
    {
        float time = 0.0f;
        float strength = 0.0f;

        DirectX::SimpleMath::Vector2 screenSize =
            DirectX::SimpleMath::Vector2::Zero;
    };


private:
    DirectX::SimpleMath::Vector2 m_screenSize =
        DirectX::SimpleMath::Vector2::Zero;

    void DrawInternal(
        ID3D11DeviceContext* context,
        ID3D11ShaderResourceView* sceneTexture,
        const DirectX::SimpleMath::Matrix& world,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        float strength,
        DirectX::CommonStates* states
    );

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_vertexBuffer;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_indexBuffer;

    Microsoft::WRL::ComPtr<ID3D11VertexShader>
        m_vertexShader;

    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_pixelShader;

    Microsoft::WRL::ComPtr<ID3D11InputLayout>
        m_inputLayout;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_matrixBuffer;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_distortionBuffer;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_noiseTexture;

    float m_time = 0.0f;

    // 機体速度に応じたノイズの流速
    float m_flowSpeedRatio = 0.0f;
};