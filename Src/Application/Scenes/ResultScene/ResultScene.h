#pragma once

#include "../BaseScene/BaseScene.h"
#include "../SceneManager.h"

#include <wrl/client.h>

class ResultScene : public BaseScene
{
public:
    ResultScene() = default;
    ~ResultScene() override = default;

    void Init(ID3D11Device* device) override;
    void Update(float dt) override;

    void OnWindowSizeChanged(
        int width,
        int height
    ) override;

    void DrawSprite(
        DirectX::SpriteBatch* spriteBatch
    ) override;

private:

    // =========================
    // Screen Size
    // =========================

    float m_screenWidth = 1280.0f;
    float m_screenHeight = 720.0f;

    float m_uiScale = 1.0f;

    SceneManager::ResultType m_resultType =
        SceneManager::ResultType::None;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_clearTexture;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_failedTexture;
};