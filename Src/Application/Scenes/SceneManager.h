#pragma once

#include <memory>
#include "BaseScene/BaseScene.h"

class ModelRenderer;

class SceneManager
{
public:
    enum class SceneType
    {
        Title,
        Game,
        Result
    };

    enum class ResultType
    {
        None,
        Clear,
        Failed
    };

    static SceneManager& Instance()
    {
        static SceneManager instance;
        return instance;
    }

    void Init(ID3D11Device* device);
    void Update(float dt);
    void OnWindowSizeChanged(int width, int height);

    bool TryGetRenderCamera(
        DirectX::SimpleMath::Matrix& view,
        DirectX::SimpleMath::Matrix& projection,
        DirectX::SimpleMath::Vector3& position
    ) const;

    void Draw(
        ID3D11DeviceContext* context,
        ModelRenderer* modelRenderer,
        DirectX::CommonStates* states,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& proj
    );

    void DrawSprite(DirectX::SpriteBatch* spriteBatch);

    void DrawHeatDistortion(
        ID3D11DeviceContext* context,
        ID3D11ShaderResourceView* sceneTexture,
        DirectX::CommonStates* states
    );

    void ChangeScene(SceneType nextScene);

    // 最終的な画面全体のフェードに使用する透明度 (0～1)
    float GetFadeAlpha() const;
    void OnFramePresented();

    void SetResultType(ResultType result)
    {
        m_resultType = result;
    }

    ResultType GetResultType() const
    {
        return m_resultType;
    }

    float GetSpeedBlurStrength() const;

private:
    SceneManager() = default;
    ~SceneManager() = default;

    void ApplySceneChange();

    enum class FadeState
    {
        None,
        FadeOut,
        FadeIn
    };

    static constexpr float FadeOutSeconds = 0.65f;
    static constexpr float FadeInSeconds = 0.85f;

    FadeState m_fadeState = FadeState::None;
    float m_fadeProgress = 0.0f;
    bool m_blackFramePresented = false;

    ID3D11Device* m_device = nullptr; // Gameが所有するデバイスへの参照

    std::unique_ptr<BaseScene> m_currentScene;

    // 現在のクライアント領域のサイズ
    int m_screenWidth = 1280;
    int m_screenHeight = 720;

    bool m_sceneChangeRequested = false;
    SceneType m_nextSceneType = SceneType::Title;
	SceneType m_currentSceneType = SceneType::Title;

    ResultType m_resultType = ResultType::None;
};
