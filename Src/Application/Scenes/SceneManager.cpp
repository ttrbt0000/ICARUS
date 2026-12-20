#include "pch.h"
#include "SceneManager.h"

#include "TitleScene/TitleScene.h"
#include "GameScene/GameScene.h"
#include "ResultScene/ResultScene.h"

#include <algorithm>

void SceneManager::Init(ID3D11Device* device)
{
    m_device = device;
    m_currentScene.reset();
    m_sceneChangeRequested = false;
    m_fadeState = FadeState::None;
    m_fadeProgress = 1.0f;
    m_blackFramePresented = false;
    m_resultType = ResultType::None;
    ChangeScene(SceneType::Title);
}

void SceneManager::OnWindowSizeChanged(
    int width,
    int height
)
{
    if (width <= 0 || height <= 0)
    {
        return;
    }

    m_screenWidth = width;
    m_screenHeight = height;

    // 現在のシーンにサイズ変更を通知
    if (m_currentScene)
    {
        m_currentScene->OnWindowSizeChanged(
            m_screenWidth,
            m_screenHeight
        );
    }
}

void SceneManager::ChangeScene(SceneType nextScene)
{
    // 暗転中は最初の遷移要求を維持する。
    if (m_sceneChangeRequested)
    {
        return;
    }

    m_nextSceneType = nextScene;
    m_sceneChangeRequested = true;

    if (m_currentScene)
    {
        m_fadeState = FadeState::FadeOut;
        m_blackFramePresented = false;
    }
}

void SceneManager::ApplySceneChange()
{
    if (!m_sceneChangeRequested)
    {
        return;
    }

    m_sceneChangeRequested = false;

    std::unique_ptr<BaseScene> nextScene;

    switch (m_nextSceneType)
    {
    case SceneType::Title:
        nextScene = std::make_unique<TitleScene>();
        break;

    case SceneType::Game:
        nextScene = std::make_unique<GameScene>();
        break;

    case SceneType::Result:
        nextScene = std::make_unique<ResultScene>();
        break;
    }

    if (!nextScene)
    {
        return;
    }

    m_currentScene = std::move(nextScene);

    m_currentScene->Init(m_device);

    // 新しいシーンに現在の画面サイズを通知
    m_currentScene->OnWindowSizeChanged(
        m_screenWidth,
        m_screenHeight
    );

    m_currentSceneType = m_nextSceneType;
}

void SceneManager::Update(float dt)
{
    const float fadeDt = std::clamp(dt, 0.0f, 0.1f);

    // 初回起動は暗転を待たずタイトルを生成し、明転する。
    if (!m_currentScene)
    {
        ApplySceneChange();
        if (m_currentScene)
        {
            m_fadeProgress = 1.0f;
            m_fadeState = FadeState::FadeIn;
        }
        return;
    }

    if (m_fadeState == FadeState::FadeOut)
    {
        // 真っ黒なフレームのPresent後に次のシーンを生成する。
        if (m_blackFramePresented)
        {
            m_blackFramePresented = false;
            ApplySceneChange();
            m_fadeProgress = 1.0f;
            m_fadeState = FadeState::FadeIn;
            return;
        }

        // タイトルの背景飛行は暗転中も継続する。
        // Game/Resultは遷移要求時点の状態を維持する。
        if (m_currentSceneType == SceneType::Title)
        {
            m_currentScene->Update(dt);
        }

        m_fadeProgress = std::min(
            1.0f, m_fadeProgress + fadeDt / FadeOutSeconds
        );
        return;
    }

    // 明転中も新しいシーンを通常更新する。
    // この間の新しい遷移要求も受け付ける。
    if (m_fadeState == FadeState::FadeIn)
    {
        m_fadeProgress = std::max(
            0.0f, m_fadeProgress - fadeDt / FadeInSeconds
        );
        if (m_fadeProgress <= 0.0f)
        {
            m_fadeState = FadeState::None;
        }
    }

    m_currentScene->Update(dt);
}

float SceneManager::GetFadeAlpha() const
{
    // Smoothstep: 暗転・明転の始点と終点を滑らかにする。
    const float t = std::clamp(m_fadeProgress, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

void SceneManager::OnFramePresented()
{
    if (m_fadeState == FadeState::FadeOut && m_fadeProgress >= 1.0f)
    {
        m_blackFramePresented = true;
    }
}

// =========================
// Render Camera
// =========================

bool SceneManager::TryGetRenderCamera(
    DirectX::SimpleMath::Matrix& view,
    DirectX::SimpleMath::Matrix& projection,
    DirectX::SimpleMath::Vector3& position
) const
{
    if (!m_currentScene)
    {
        return false;
    }

    return m_currentScene->TryGetRenderCamera(
        view,
        projection,
        position
    );
}

void SceneManager::Draw(
    ID3D11DeviceContext* context,
    ModelRenderer* modelRenderer,
    DirectX::CommonStates* states,
    const DirectX::SimpleMath::Matrix& view,
    const DirectX::SimpleMath::Matrix& proj
)
{
    if (m_currentScene)
    {
        m_currentScene->Draw(
            context,
            modelRenderer,
            states,
            view,
            proj
        );
    }
}

void SceneManager::DrawSprite(DirectX::SpriteBatch* spriteBatch)
{
    if (m_currentScene)
    {
        m_currentScene->DrawSprite(spriteBatch);
    }
}

void SceneManager::DrawHeatDistortion(
    ID3D11DeviceContext* context,
    ID3D11ShaderResourceView* sceneTexture,
    DirectX::CommonStates* states
)
{
    if (m_currentScene)
    {
        m_currentScene->DrawHeatDistortion(
            context,
            sceneTexture,
            states
        );
    }
}


float SceneManager::GetSpeedBlurStrength() const
{
    // GameScene以外では無効
    if (m_currentSceneType != SceneType::Game ||
        !m_currentScene)
    {
        return 0.0f;
    }

    // SceneType::GameではGameSceneが生成される
    const auto* gameScene =
        static_cast<const GameScene*>(
            m_currentScene.get()
            );

    return gameScene->GetSpeedBlurStrength();
}
