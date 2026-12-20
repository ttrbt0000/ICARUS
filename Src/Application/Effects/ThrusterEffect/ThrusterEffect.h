#pragma once

#include <d3d11.h>
#include <wrl/client.h>

#include <SimpleMath.h>
#include <CommonStates.h>

class ThrusterEffect
{
public:

    bool Initialize(
        ID3D11Device* device,
        const wchar_t* texturePath
    );

    void Draw(
        ID3D11DeviceContext* context,
        const DirectX::SimpleMath::Vector3& position,
        const DirectX::SimpleMath::Vector3& cameraPosition,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        const DirectX::SimpleMath::Vector2& size,
        float alpha,
        DirectX::CommonStates* states
    );

    void DrawDirectional(
        ID3D11DeviceContext* context,
        const DirectX::SimpleMath::Vector3& position,
        const DirectX::SimpleMath::Vector3& direction,
        const DirectX::SimpleMath::Vector3& cameraPosition,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        const DirectX::SimpleMath::Vector2& size,
        float alpha,
        DirectX::CommonStates* states
    );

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


    struct EffectBuffer
    {
        float alpha = 1.0f;

        float padding[3]{};
    };


private:

    void DrawInternal(
        ID3D11DeviceContext* context,
        const DirectX::SimpleMath::Matrix& world,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        float alpha,
        DirectX::CommonStates* states
    );

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_vertexBuffer;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_indexBuffer;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_texture;

    Microsoft::WRL::ComPtr<ID3D11VertexShader>
        m_vertexShader;

    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_pixelShader;

    Microsoft::WRL::ComPtr<ID3D11InputLayout>
        m_inputLayout;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_matrixBuffer;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_effectBuffer;
};