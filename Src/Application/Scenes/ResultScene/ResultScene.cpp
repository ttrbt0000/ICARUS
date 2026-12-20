#include "pch.h"
#include "ResultScene.h"

#include "../../../Framework/Input/InputManager.h"
#include "../../Config/FlightTuning.h"
#include <algorithm>

#include <WICTextureLoader.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;

void ResultScene::Init(ID3D11Device* device)
{
    m_resultType =
        SceneManager::Instance().GetResultType();


    // =========================
    // CLEAR
    // =========================

    HRESULT hr =
        DirectX::CreateWICTextureFromFile(
            device,
            L"Assets/Textures/UI/Result/Clear.png",
            nullptr,
            m_clearTexture.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "Clear Texture Load Failed!\n"
        );
    }


    // =========================
    // FAILED
    // =========================

    hr =
        DirectX::CreateWICTextureFromFile(
            device,
            L"Assets/Textures/UI/Result/Failed.png",
            nullptr,
            m_failedTexture.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "Failed Texture Load Failed!\n"
        );
    }

    InputManager::Instance().SetMouseModeAbsolute();
}

// =========================
// Window Resize
// =========================

void ResultScene::OnWindowSizeChanged(
    int width,
    int height
)
{
    if (width <= 0 || height <= 0)
    {
        return;
    }

    m_screenWidth =
        static_cast<float>(width);

    m_screenHeight =
        static_cast<float>(height);

    // アスペクト比を維持したUI倍率
    m_uiScale = std::min(
        m_screenWidth / FlightTuning::Screen::Width,
        m_screenHeight / FlightTuning::Screen::Height
    );
}

void ResultScene::Update(float dt)
{
    (void)dt;

    auto& input =
        InputManager::Instance();

    if (input.IsKeyTriggered(
        Keyboard::Keys::Space
    ) ||
        input.IsKeyTriggered(
            Keyboard::Keys::Enter
        ))
    {
        SceneManager::Instance().SetResultType(
            SceneManager::ResultType::None
        );

        SceneManager::Instance().ChangeScene(
            SceneManager::SceneType::Title
        );
    }
}

void ResultScene::DrawSprite(
    DirectX::SpriteBatch* spriteBatch
)
{
    if (!spriteBatch)
    {
        return;
    }

    // =========================
    // UI Layout
    // =========================

    const float designWidth =
        FlightTuning::Screen::Width;

    const float designHeight =
        FlightTuning::Screen::Height;

    // 基準解像度の描画領域を中央に配置
    const Vector2 uiOrigin(
        (m_screenWidth
            - designWidth * m_uiScale) * 0.5f,

        (m_screenHeight
            - designHeight * m_uiScale) * 0.5f
    );

    // 基準座標を実際の描画座標に変換
    const Vector2 position =
        uiOrigin
        + Vector2(440.0f, 280.0f) * m_uiScale;

    // =========================
    // Result Texture
    // =========================

    ID3D11ShaderResourceView* resultTexture =
        nullptr;

    if (m_resultType ==
        SceneManager::ResultType::Clear)
    {
        resultTexture = m_clearTexture.Get();
    }
    else if (m_resultType ==
        SceneManager::ResultType::Failed)
    {
        resultTexture = m_failedTexture.Get();
    }

    // =========================
    // Draw Result
    // =========================

    if (resultTexture)
    {
        spriteBatch->Draw(
            resultTexture,
            position,
            nullptr,
            Colors::White,
            0.0f,
            Vector2::Zero,
            m_uiScale
        );
    }
}