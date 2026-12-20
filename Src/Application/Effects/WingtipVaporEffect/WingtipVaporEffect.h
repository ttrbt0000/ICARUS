#pragma once

#include <d3d11.h>
#include <wrl/client.h>

#include <SimpleMath.h>
#include <Effects.h>
#include <PrimitiveBatch.h>
#include <VertexTypes.h>

#include <deque>
#include <memory>

class WingtipVaporEffect
{
public:


    WingtipVaporEffect() = default;
    ~WingtipVaporEffect() = default;

    bool Initialize(ID3D11Device* device);

    void Draw(
        ID3D11DeviceContext* context,
        const DirectX::SimpleMath::Vector3& cameraPosition,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection
    );

    void Update(
        float dt,
        const DirectX::SimpleMath::Vector3& position,
        float strength
    );

    void Reset();

    bool HasVisibleTrail() const;

private:
    struct TrailPoint
    {
        DirectX::SimpleMath::Vector3 position;

        float age = 0.0f;
        float strength = 0.0f;
    };

    // 保存された軌跡
    std::deque<TrailPoint> m_points;

    // 前フレームの翼端座標
    DirectX::SimpleMath::Vector3 m_previousPosition =
        DirectX::SimpleMath::Vector3::Zero;

    bool m_hasPreviousPosition = false;

    // 最後に座標を追加してからの経過時間
    float m_sampleTimer = 0.0f;

    // 前フレームのベイパー発生強度
    float m_previousStrength = 0.0f;

    // =========================
    // Rendering Resources
    // =========================

    std::unique_ptr<DirectX::BasicEffect> m_effect;

    std::unique_ptr<
        DirectX::PrimitiveBatch<DirectX::VertexPositionColor>
    > m_batch;

    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
};