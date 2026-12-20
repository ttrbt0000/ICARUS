
#pragma once

#include <d3d11.h>
#include <SpriteBatch.h>
#include <CommonStates.h>
#include <SimpleMath.h>

class ModelRenderer;

class BaseScene
{
public:
    BaseScene() = default;
    virtual ~BaseScene() = default;

    virtual void Init(ID3D11Device* /*device*/) {}

    virtual void Update(float /*dt*/) {}

    // =========================
    // Render Camera
    // =========================

    virtual bool TryGetRenderCamera(
        DirectX::SimpleMath::Matrix& /*view*/,
        DirectX::SimpleMath::Matrix& /*projection*/,
        DirectX::SimpleMath::Vector3& /*position*/
    ) const
    {
        return false;
    }

    virtual void OnWindowSizeChanged(
        int /*width*/,
        int /*height*/
    ) {
    }

    virtual void Draw(
        ID3D11DeviceContext* /*context*/,
        ModelRenderer* /*modelRenderer*/,
        DirectX::CommonStates* /*states*/,
        const DirectX::SimpleMath::Matrix& /*view*/,
        const DirectX::SimpleMath::Matrix& /*proj*/
    ) {
    }

    virtual void DrawSprite(
        DirectX::SpriteBatch* /*spriteBatch*/
    ) {
    }

    virtual void DrawHeatDistortion(
        ID3D11DeviceContext* /*context*/,
        ID3D11ShaderResourceView* /*sceneTexture*/,
        DirectX::CommonStates* /*states*/
    ) {
    }
};
