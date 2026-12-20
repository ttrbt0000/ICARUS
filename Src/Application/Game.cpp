//
// Game.cpp
//

#include "pch.h"
#include "Game.h"
#include "Scenes/SceneManager.h"
#include "../Framework/Input/InputManager.h"
#include "../Framework/Sound/SoundManager.h"
#include "Config/FlightTuning.h"
#include "DebugTools/DebugSettings.h"
#include "DebugTools/DebugController.h"

#include <d3dcompiler.h>

#pragma comment(lib, "d3dcompiler.lib")

extern void ExitGame() noexcept;

using namespace DirectX;
using namespace DirectX::SimpleMath;
using Microsoft::WRL::ComPtr;

namespace
{
    struct alignas(16) SpeedBlurConstants
    {
        float strength = 0.0f;
        float radius = 0.03f;
        float padding[2] = {};
    };

    struct alignas(16) TerrainMotionBlurConstants
    {
        float strength = 0.0f;
        float maxBlurPixels = 0.0f;
        float minBlurPixels = 0.0f;
        float motionScale = 0.0f;
    };
}

Game::Game() noexcept(false)
{
    m_deviceResources = std::make_unique<DX::DeviceResources>();
    m_deviceResources->RegisterDeviceNotify(this);
}

Game::~Game()
{
    SoundManager::Instance().Reset();
}

// Initialize the Direct3D resources required to run.
void Game::Initialize(HWND window, int width, int height)
{
    m_deviceResources->SetWindow(window, width, height);

    m_deviceResources->CreateDeviceResources();
    CreateDeviceDependentResources();

    m_deviceResources->CreateWindowSizeDependentResources();
    CreateWindowSizeDependentResources();

    // シーンマネージャーの初期化
    auto device = m_deviceResources->GetD3DDevice();

    SceneManager::Instance().Init(device);

    // 起動時の画面サイズを通知
    SceneManager::Instance().OnWindowSizeChanged(
        width,
        height
    );

    InputManager::Instance().Init(window);

    SoundManager::Instance().Init();

    SoundManager::Instance().Load(
        "PlayerShot",
        L"Assets/Sounds/PlayerShot.wav"
    );

    SoundManager::Instance().Load(
        "Hit",
        L"Assets/Sounds/Hit.wav"
    );

    SoundManager::Instance().Load(
        "Explosion",
        L"Assets/Sounds/Explosion.wav"
    );
}

#pragma region Frame Update
// Executes the basic game loop.
void Game::Tick()
{
    m_timer.Tick([&]()
        {
            Update(m_timer);
        });

    Render();
}

// Updates the world.
void Game::Update(DX::StepTimer const& timer)
{
    auto dt = static_cast<float>(timer.GetElapsedSeconds());


    // =========================
    // Window Title FPS
    // =========================

    const double totalSeconds =
        timer.GetTotalSeconds();

    // 1秒ごとにタイトルを更新
    if (totalSeconds - m_lastFPSUpdateTime >= 1.0)
    {
        m_lastFPSUpdateTime = totalSeconds;

        const uint32_t fps =
            timer.GetFramesPerSecond();

        // ウィンドウタイトルを作成
        const std::wstring title =
            L"ICARUS | FPS: "
            + std::to_wstring(fps);

        // ウィンドウタイトルを変更
        SetWindowTextW(
            m_deviceResources->GetWindow(),
            title.c_str()
        );
    }

    InputManager::Instance().Update();

    if (InputManager::Instance().IsKeyTriggered(Keyboard::Keys::Escape))
    {
        ExitGame();
    }

    // Debug Key Update
    DebugController::Update();

    SoundManager::Instance().Update();

    // シーンマネージャーの更新サイクルを実行
    SceneManager::Instance().Update(dt);

}
#pragma endregion

#pragma region Frame Render
// Draws the scene.
void Game::Render()
{
    if (m_timer.GetFrameCount() == 0)
    {
        return;
    }


    // ==========================
    // Render Delta Time
    // ==========================

    const auto currentRenderTime =
        std::chrono::steady_clock::now();

    float renderDeltaTime = 0.0f;

    if (m_previousRenderTime !=
        std::chrono::steady_clock::time_point{})
    {
        renderDeltaTime =
            std::chrono::duration<float>(
                currentRenderTime -
                m_previousRenderTime
            ).count();
    }

    m_previousRenderTime = currentRenderTime;

    // ==========================
    // Terrain Motion FPS Correction
    // ==========================

    constexpr float referenceDeltaTime =
        1.0f /
        FlightTuning::MotionBlur::Terrain::ReferenceFPS;

    float terrainMotionScale = 0.0f;

    // 極端に短い描画間隔や処理停止時を除外
    if (renderDeltaTime >= 0.001f &&
        renderDeltaTime <= 0.1f)
    {
        terrainMotionScale =
            referenceDeltaTime / renderDeltaTime;
    }



    m_deviceResources->PIXBeginEvent(
        L"Render"
    );

    auto context =
        m_deviceResources
        ->GetD3DDeviceContext();

    auto backBufferRTV =
        m_deviceResources
        ->GetRenderTargetView();

    auto depthStencil =
        m_deviceResources
        ->GetDepthStencilView();

    const auto viewport =
        m_deviceResources
        ->GetScreenViewport();


    // ==========================
    // 1. SceneTextureへ3D描画
    // ==========================

    ID3D11RenderTargetView*
        sceneRTV =
        m_sceneRTV.Get();

    context->OMSetRenderTargets(
        1,
        &sceneRTV,
        depthStencil
    );


    const float clearColor[4] =
    {
        0.0f,
        0.0f,
        0.0f,
        1.0f
    };

    context->ClearRenderTargetView(
        sceneRTV,
        clearColor
    );

    // ==========================
    // Terrain Motion Clear
    // ==========================

    if (m_terrainMotionRTV)
    {
        const float motionClearColor[4] =
        {
            0.0f,
            0.0f,
            0.0f,
            0.0f
        };

        context->ClearRenderTargetView(
            m_terrainMotionRTV.Get(),
            motionClearColor
        );
    }

    context->ClearDepthStencilView(
        depthStencil,
        D3D11_CLEAR_DEPTH |
        D3D11_CLEAR_STENCIL,
        1.0f,
        0
    );

    context->RSSetViewports(
        1,
        &viewport
    );

    // ==========================
    // Atmosphere Camera
    // ==========================

    Matrix atmosphereView = Matrix::Identity;

    Matrix atmosphereProjection = Matrix::Identity;

    Vector3 atmosphereCameraPosition = Vector3::Zero;

    const bool hasAtmosphereCamera =
        SceneManager::Instance().TryGetRenderCamera(
            atmosphereView,
            atmosphereProjection,
            atmosphereCameraPosition
        );

    // ==========================
    // Sky Background
    // ==========================

    const bool useAtmosphere =
        FlightTuning::Atmosphere::Enabled &&
        m_atmosphereRenderer.IsInitialized() &&
        hasAtmosphereCamera &&
        m_states != nullptr;

    const bool drawAtmosphereSky =
        useAtmosphere &&
        DebugSettings::Graphics::AtmosphereSky;

    // LUT Update / Atmosphere Sky
    if (useAtmosphere)
    {
        m_atmosphereRenderer.Draw(
            context,
            m_states.get(),
            atmosphereView,
            atmosphereProjection,
            atmosphereCameraPosition,
            drawAtmosphereSky
        );
    }

    // Legacy Sky Gradient
    if (!drawAtmosphereSky &&
        m_skyGradientSRV &&
        m_spriteBatch &&
        m_states)
    {
        RECT skyRect{};

        skyRect.left = 0;
        skyRect.top = 0;

        skyRect.right =
            static_cast<LONG>(viewport.Width);

        skyRect.bottom =
            static_cast<LONG>(viewport.Height);

        m_spriteBatch->Begin(
            DirectX::SpriteSortMode_Deferred,
            m_states->Opaque(),
            m_states->LinearClamp(),
            m_states->DepthNone(),
            m_states->CullNone()
        );

        m_spriteBatch->Draw(
            m_skyGradientSRV.Get(),
            skyRect
        );

        m_spriteBatch->End();
    }

    context->OMSetDepthStencilState(
        m_states->DepthDefault(),
        0
    );

    context->RSSetState(
        m_states->CullNone()
    );

    // ==========================
    // Terrain Motion RTV
    // ==========================

    if (m_modelRenderer)
    {
        m_modelRenderer->SetTerrainMotionRTV(
            m_terrainMotionRTV.Get()
        );
    }

    // ==========================
    // Bind Aerial Perspective for Scene
    // ==========================

    bool skyViewReady = false;

    const bool aerialPerspectiveReady =
        m_atmosphereRenderer.BindAerialPerspectiveForScene(
            context,
            m_states->LinearClamp(),
            useAtmosphere,
            skyViewReady
        );

    // ==========================
    // Aerial Perspective Parameters
    // ==========================

    if (m_modelRenderer)
    {
        m_modelRenderer->SetAerialPerspectiveParameters(
            viewport,

            FlightTuning::Atmosphere::
            WorldUnitKm,

            FlightTuning::Atmosphere::
            AerialPerspectiveMaxDistanceKm,

            static_cast<float>(
                FlightTuning::Atmosphere::
                AerialPerspectiveLUTDepth
                ),

            DebugSettings::Graphics::AerialPerspective
            ? FlightTuning::Atmosphere::AerialPerspectiveStrength
            : 0.0f,

            aerialPerspectiveReady
        );

        // ==========================
        // Sky View Scene Parameters
        // ==========================

        m_modelRenderer->SetSkyViewSceneParameters(
            DirectX::XMFLOAT3(
                FlightTuning::Atmosphere::SunDirectionX,
                FlightTuning::Atmosphere::SunDirectionY,
                FlightTuning::Atmosphere::SunDirectionZ
            ),

            skyViewReady,

            FlightTuning::Atmosphere::
            ReferenceLevel,

            FlightTuning::Atmosphere::
            BottomRadiusKm,

            static_cast<float>(
                FlightTuning::Atmosphere::
                SkyViewLUTWidth
                ),

            static_cast<float>(
                FlightTuning::Atmosphere::
                SkyViewLUTHeight
                )
        );
    }

    // ==========================
    // Scene Rendering
    // ==========================

    SceneManager::Instance().Draw(
        context,
        m_modelRenderer.get(),
        m_states.get(),
        m_view,
        m_proj
    );

    // ==========================
    // Unbind Aerial Perspective
    // ==========================

    m_atmosphereRenderer.UnbindAerialPerspectiveForScene(
        context
    );

    // ==========================
    // Reset Terrain Motion RTV
    // ==========================

    if (m_modelRenderer)
    {
        m_modelRenderer->DisableAerialPerspective();

        m_modelRenderer->SetTerrainMotionRTV(
            nullptr
        );
    }


    // ==========================
    // Terrain Motion Blur (HDR)
    // ==========================

    const bool enableTerrainMotionBlur =
        DebugSettings::Graphics::TerrainMotionBlur;

    // ==========================
    // Terrain Motion Blur Settings
    // ==========================

    if (m_terrainMotionBlurCB)
    {
        TerrainMotionBlurConstants terrainBlurData{};

        terrainBlurData.strength =
            FlightTuning::MotionBlur::Terrain::Strength;

        terrainBlurData.maxBlurPixels =
            FlightTuning::MotionBlur::Terrain::MaxBlurPixels;

        terrainBlurData.minBlurPixels =
            FlightTuning::MotionBlur::Terrain::MinBlurPixels;

        terrainBlurData.motionScale =
            terrainMotionScale;

        context->UpdateSubresource(
            m_terrainMotionBlurCB.Get(),
            0,
            nullptr,
            &terrainBlurData,
            0,
            0
        );
    }

    // 以下、既存のブラー描画処理
    if (enableTerrainMotionBlur &&
        m_terrainMotionBlurPS &&
        m_terrainMotionBlurCB &&
        m_terrainMotionSRV &&
        m_heatSourceTexture &&
        m_heatSourceSRV &&
        m_sceneTexture &&
        m_spriteBatch &&
        m_states)
    {
        // SceneTextureを描画先から解除
        context->OMSetRenderTargets(
            0, nullptr, nullptr
        );

        // SRVの競合を防止
        ID3D11ShaderResourceView* nullSRVs[3] =
        {
            nullptr, nullptr, nullptr
        };

        context->PSSetShaderResources(
            0, 3, nullSRVs
        );

        // ブラー適用前のHDR画像をコピー
        context->CopyResource(
            m_heatSourceTexture.Get(),
            m_sceneTexture.Get()
        );

        // SceneTextureへ書き戻す
        context->OMSetRenderTargets(
            1,
            &sceneRTV,
            nullptr
        );

        RECT terrainBlurRect{};

        terrainBlurRect.right =
            static_cast<LONG>(viewport.Width);

        terrainBlurRect.bottom =
            static_cast<LONG>(viewport.Height);

        // ==========================
        // Fullscreen Motion Blur
        // ==========================

        m_spriteBatch->Begin(
            DirectX::SpriteSortMode_Deferred,
            m_states->Opaque(),
            m_states->PointClamp(),
            m_states->DepthNone(),
            m_states->CullNone(),

            [this, context]()
            {
                context->PSSetShader(
                    m_terrainMotionBlurPS.Get(),
                    nullptr,
                    0
                );

                // Terrain Motion Blur Constant Buffer
                ID3D11Buffer* terrainBlurCB =
                    m_terrainMotionBlurCB.Get();

                context->PSSetConstantBuffers(
                    0, 1, &terrainBlurCB
                );

                // MotionTexture (t1)
                ID3D11ShaderResourceView* motionSRV =
                    m_terrainMotionSRV.Get();

                context->PSSetShaderResources(
                    1, 1, &motionSRV
                );
            }

        );

        // SceneTextureのコピーをt0へ設定
        m_spriteBatch->Draw(
            m_heatSourceSRV.Get(),
            terrainBlurRect
        );

        m_spriteBatch->End();

        // 使用したSRVを解除
        context->PSSetShaderResources(
            0, 3, nullSRVs
        );

        // Heat Distortion用に深度バッファを復元
        context->OMSetRenderTargets(
            1,
            &sceneRTV,
            depthStencil
        );

        context->OMSetDepthStencilState(
            m_states->DepthDefault(),
            0
        );
    }

    // ==========================
    // Heat Distortion (HDR)
    // ==========================

    if (FlightTuning::HeatDistortion::Enabled &&
        m_heatSourceTexture &&
        m_heatSourceSRV &&
        m_sceneTexture)
    {
        // SceneTextureを描画先から解除
        context->OMSetRenderTargets(
            0, nullptr, nullptr
        );

        // SRVの競合を防ぐ
        ID3D11ShaderResourceView* nullSRVs[2] =
        {
            nullptr, nullptr
        };

        context->PSSetShaderResources(
            0, 2, nullSRVs
        );

        // 歪ませる前の背景をコピー
        context->CopyResource(
            m_heatSourceTexture.Get(),
            m_sceneTexture.Get()
        );

        // SceneTextureへ描画を再開
        context->OMSetRenderTargets(
            1,
            &sceneRTV,
            depthStencil
        );

        // コピーした背景から熱歪みを描画
        SceneManager::Instance().DrawHeatDistortion(
            context,
            m_heatSourceSRV.Get(),
            m_states.get()
        );
    }


    // ==========================
    // Speed Radial Blur (HDR)
    // ==========================

    const bool enableSpeedRadialBlur =
        DebugSettings::Graphics::RadialBlur;

    const float blurStrength =
        SceneManager::Instance()
        .GetSpeedBlurStrength();

    if (enableSpeedRadialBlur &&
        blurStrength > 0.001f &&
        m_speedBlurPS &&
        m_speedBlurCB &&
        m_heatSourceTexture &&
        m_heatSourceSRV &&
        m_sceneTexture)
    {
        // 描画先を一旦解除
        context->OMSetRenderTargets(
            0, nullptr, nullptr
        );

        // SRV競合を防止
        ID3D11ShaderResourceView* nullSRVs[2] =
        {
            nullptr, nullptr
        };

        context->PSSetShaderResources(
            0, 2, nullSRVs
        );

        // HeatDistortion適用済みのHDR画像をコピー
        context->CopyResource(
            m_heatSourceTexture.Get(),
            m_sceneTexture.Get()
        );

        // SceneTextureへ描画
        context->OMSetRenderTargets(
            1,
            &sceneRTV,
            nullptr
        );

        // ブラー設定
        SpeedBlurConstants blurData{};
        blurData.strength = blurStrength;
        blurData.radius = FlightTuning::MotionBlur::Radial::Radius;

        context->UpdateSubresource(
            m_speedBlurCB.Get(),
            0,
            nullptr,
            &blurData,
            0,
            0
        );

        RECT blurRect{};
        blurRect.right =
            static_cast<LONG>(viewport.Width);
        blurRect.bottom =
            static_cast<LONG>(viewport.Height);

        // 全画面描画
        m_spriteBatch->Begin(
            DirectX::SpriteSortMode_Deferred,
            m_states->Opaque(),
            m_states->LinearClamp(),
            m_states->DepthNone(),
            m_states->CullNone(),
            [this, context]()
            {
                context->PSSetShader(
                    m_speedBlurPS.Get(),
                    nullptr,
                    0
                );

                ID3D11Buffer* cb =
                    m_speedBlurCB.Get();

                context->PSSetConstantBuffers(
                    0, 1, &cb
                );
            }
        );

        m_spriteBatch->Draw(
            m_heatSourceSRV.Get(),
            blurRect
        );

        m_spriteBatch->End();

        // 使用したSRVを解除
        ID3D11ShaderResourceView* nullSRV =
            nullptr;

        context->PSSetShaderResources(
            0, 1, &nullSRV
        );
    }


    // ==========================
    // 2. BackBufferへ切替
    // ==========================

    context->OMSetRenderTargets(
        1,
        &backBufferRTV,
        depthStencil
    );


    const float backClear[4] =
    {
        0.0f,
        0.0f,
        0.0f,
        1.0f
    };

    context->ClearRenderTargetView(
        backBufferRTV,
        backClear
    );


    // ==========================
    // 3. SceneTextureを画面全体へ
    // ==========================

    RECT screenRect{};

    screenRect.left = 0;
    screenRect.top = 0;

    screenRect.right =
        static_cast<LONG>(
            viewport.Width
            );

    screenRect.bottom =
        static_cast<LONG>(
            viewport.Height
            );


    // ==========================
    // Terrain Motion Debug Switch
    // ==========================

    constexpr bool terrainMotionDebug =
        FlightTuning::MotionBlur::Terrain::DebugEnabled;

    const bool showTerrainMotion =
        terrainMotionDebug &&
        m_terrainMotionDebugPS &&
        m_terrainMotionSRV &&
        m_terrainMotionBlurCB;

    m_spriteBatch->Begin(
        DirectX::SpriteSortMode_Deferred,
        m_states->Opaque(),
        showTerrainMotion
        ? m_states->PointClamp()
        : m_states->LinearClamp(),
        m_states->DepthNone(),
        nullptr,
        [this, context, showTerrainMotion]()
        {
            context->PSSetShader(
                showTerrainMotion
                ? m_terrainMotionDebugPS.Get()
                : m_toneMapPS.Get(),
                nullptr,
                0
            );

            if (showTerrainMotion)
            {
                ID3D11Buffer* cb =
                    m_terrainMotionBlurCB.Get();

                context->PSSetConstantBuffers(
                    0, 1, &cb
                );
            }
        }
    );

    m_spriteBatch->Draw(
        showTerrainMotion
        ? m_terrainMotionSRV.Get()
        : m_sceneSRV.Get(),
        screenRect
    );

    m_spriteBatch->End();

    // 使用したSRVを解除
    ID3D11ShaderResourceView* nullMotionSRV =
        nullptr;

    context->PSSetShaderResources(
        0, 1, &nullMotionSRV
    );


    // ==========================
    // 4. HUD
    // ==========================

    m_spriteBatch->Begin(
        DirectX::SpriteSortMode_Deferred,
        m_states->NonPremultiplied()
    );

    SceneManager::Instance().DrawSprite(
        m_spriteBatch.get()
    );

    // UIを含む画面全体に黒を合成する。
    // NonPremultipliedのSpriteBatch内で最後に描画する。
    const float fadeAlpha = SceneManager::Instance().GetFadeAlpha();
    if (m_fadeSRV && fadeAlpha > 0.0f)
    {
        m_spriteBatch->Draw(
            m_fadeSRV.Get(),
            screenRect,
            DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, fadeAlpha)
        );
    }

    m_spriteBatch->End();




    m_deviceResources->PIXEndEvent();

    m_deviceResources->Present();
    SceneManager::Instance().OnFramePresented();
}

#pragma endregion

#pragma region Message Handlers
void Game::OnActivated()
{
    // アプリがアクティブになったときの処理
}

void Game::OnDeactivated()
{
    // アプリが非アクティブになったときの処理
}

void Game::OnSuspending()
{
    // アプリがサスペンド状態になったときの処理
}

void Game::OnResuming()
{
    m_previousRenderTime = {};
    m_timer.ResetElapsedTime();
}

void Game::OnWindowMoved()
{
    const auto r = m_deviceResources->GetOutputSize();
    m_deviceResources->WindowSizeChanged(r.right, r.bottom);
}

void Game::OnDisplayChange()
{
    m_deviceResources->UpdateColorSpace();
}

void Game::OnWindowSizeChanged(int width, int height)
{
    // 初期化前や無効なウィンドウサイズを除外
    if (!m_deviceResources->GetWindow() ||
        width <= 0 || height <= 0)
    {
        return;
    }

    // BackBuffer・DepthStencil・Viewportの更新
    if (!m_deviceResources->WindowSizeChanged(
        width, height))
    {
        return;
    }

    // ウィンドウサイズに依存するリソースの再生成
    CreateWindowSizeDependentResources();

    // 現在のシーンにサイズ変更を通知
    SceneManager::Instance().OnWindowSizeChanged(
        width,
        height
    );

    // デバッグログ
#ifdef _DEBUG
    const std::string message =
        "[Window] Resize: "
        + std::to_string(width)
        + " x "
        + std::to_string(height)
        + "\n";

    OutputDebugStringA(message.c_str());
#endif
}

// Properties
void Game::GetDefaultSize(int& width, int& height) const noexcept
{
    width = 1280;
    height = 720;
}
#pragma endregion

#pragma region Direct3D Resources
// These are the resources that depend on the device.
void Game::CreateDeviceDependentResources()
{
    auto device = m_deviceResources->GetD3DDevice();
    auto context = m_deviceResources->GetD3DDeviceContext();

    m_states = std::make_unique<CommonStates>(device);
    m_spriteBatch = std::make_unique<SpriteBatch>(context);

    // ==========================
    // Atmosphere Renderer
    // ==========================

    if (!m_atmosphereRenderer.Initialize(device))
    {
        OutputDebugStringA(
            "[Atmosphere] Initialization Failed!\n"
        );
    }

    // フェード用の不透明な白1ピクセルを生成する。
    // 描画時に黒色と透明度を指定するため外部素材は不要。
    {
        const unsigned char fadePixel[4] = { 255, 255, 255, 255 };
        D3D11_TEXTURE2D_DESC fadeDesc{};
        fadeDesc.Width = 1;
        fadeDesc.Height = 1;
        fadeDesc.MipLevels = 1;
        fadeDesc.ArraySize = 1;
        fadeDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        fadeDesc.SampleDesc.Count = 1;
        fadeDesc.Usage = D3D11_USAGE_IMMUTABLE;
        fadeDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA fadeData{};
        fadeData.pSysMem = fadePixel;
        fadeData.SysMemPitch = sizeof(fadePixel);

        Microsoft::WRL::ComPtr<ID3D11Texture2D> fadeTexture;
        HRESULT fadeHr = device->CreateTexture2D(
            &fadeDesc, &fadeData, fadeTexture.GetAddressOf()
        );
        if (SUCCEEDED(fadeHr))
        {
            fadeHr = device->CreateShaderResourceView(
                fadeTexture.Get(), nullptr,
                m_fadeSRV.ReleaseAndGetAddressOf()
            );
        }
        if (FAILED(fadeHr))
        {
            OutputDebugStringA("[SceneFade] Texture creation failed!\n");
        }
    }


    // ==========================
    // Sky Gradient Texture
    // ==========================

    // 上空から地平線方向への色
    const unsigned char skyPixels[4][4] =
    {
        { 35,  95, 175, 255 }, // 上空
        { 75, 140, 205, 255 }, // 中間
        { 145, 190, 220, 255 }, // 地平線付近
        { 145, 190, 220, 255 }  // 下部
    };


    D3D11_TEXTURE2D_DESC skyDesc{};

    skyDesc.Width = 1;
    skyDesc.Height = 4;
    skyDesc.MipLevels = 1;
    skyDesc.ArraySize = 1;
    skyDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    skyDesc.SampleDesc.Count = 1;
    skyDesc.Usage = D3D11_USAGE_IMMUTABLE;
    skyDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA skyData{};
    skyData.pSysMem = skyPixels;
    skyData.SysMemPitch = sizeof(skyPixels[0]);

    Microsoft::WRL::ComPtr<ID3D11Texture2D>
        skyTexture;

    HRESULT hrSky = device->CreateTexture2D(
        &skyDesc,
        &skyData,
        skyTexture.GetAddressOf()
    );

    if (SUCCEEDED(hrSky))
    {
        hrSky = device->CreateShaderResourceView(
            skyTexture.Get(),
            nullptr,
            m_skyGradientSRV.ReleaseAndGetAddressOf()
        );
    }

    if (SUCCEEDED(hrSky))
    {
        OutputDebugStringA(
            "[Sky] Gradient Created!\n"
        );
    }
    else
    {
        OutputDebugStringA(
            "[Sky] Gradient Creation Failed!\n"
        );
    }


    // ==========================
    // Tone Mapping Pixel Shader
    // ==========================

    Microsoft::WRL::ComPtr<ID3DBlob>
        toneMapPSBlob;

    HRESULT hrToneMapPS =
        D3DReadFileToBlob(
            L"Assets/Shaders/ToneMapPS.cso",
            toneMapPSBlob.GetAddressOf()
        );

    if (FAILED(hrToneMapPS))
    {
        OutputDebugStringA(
            "ToneMap Pixel Shader Load Failed!\n"
        );

        return;
    }

    HRESULT hrCreateToneMapPS =
        device->CreatePixelShader(
            toneMapPSBlob->GetBufferPointer(),
            toneMapPSBlob->GetBufferSize(),
            nullptr,
            m_toneMapPS.GetAddressOf()
        );

    if (FAILED(hrCreateToneMapPS))
    {
        OutputDebugStringA(
            "ToneMap Pixel Shader Create Failed!\n"
        );

        return;
    }

    OutputDebugStringA(
        "ToneMap Pixel Shader Create Success!\n"
    );

    // ModelRenderer
    m_modelRenderer =
        std::make_unique<ModelRenderer>();

    if (!m_modelRenderer->Initialize(device))
    {
        OutputDebugStringA(
            "ModelRenderer Initialize Failed!\n"
        );
    }

    // ==========================
    // Speed Blur Pixel Shader
    // ==========================

    Microsoft::WRL::ComPtr<ID3DBlob> blurBlob;

    HRESULT hrBlur = D3DReadFileToBlob(
        L"Assets/Shaders/SpeedBlurPS.cso",
        blurBlob.GetAddressOf()
    );

    if (SUCCEEDED(hrBlur))
    {
        hrBlur = device->CreatePixelShader(
            blurBlob->GetBufferPointer(),
            blurBlob->GetBufferSize(),
            nullptr,
            m_speedBlurPS.GetAddressOf()
        );
    }

    if (FAILED(hrBlur))
    {
        OutputDebugStringA(
            "[SpeedBlur] Shader Load Failed!\n"
        );
    }

    // ==========================
    // Speed Blur Constant Buffer
    // ==========================

    D3D11_BUFFER_DESC blurDesc{};

    blurDesc.ByteWidth =
        sizeof(SpeedBlurConstants);

    blurDesc.Usage = D3D11_USAGE_DEFAULT;

    blurDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;

    HRESULT hrBlurCB = device->CreateBuffer(
        &blurDesc,
        nullptr,
        m_speedBlurCB.GetAddressOf()
    );

    if (FAILED(hrBlurCB))
    {
        OutputDebugStringA(
            "[SpeedBlur] Buffer Create Failed!\n"
        );
    }


    // ==========================
    // Terrain Motion Debug Shader
    // ==========================

    Microsoft::WRL::ComPtr<ID3DBlob>
        motionDebugBlob;

    HRESULT hrMotionDebug = D3DReadFileToBlob(
        L"Assets/Shaders/TerrainMotionDebugPS.cso",
        motionDebugBlob.GetAddressOf()
    );

    if (SUCCEEDED(hrMotionDebug))
    {
        hrMotionDebug = device->CreatePixelShader(
            motionDebugBlob->GetBufferPointer(),
            motionDebugBlob->GetBufferSize(),
            nullptr,
            m_terrainMotionDebugPS.GetAddressOf()
        );
    }

    if (FAILED(hrMotionDebug))
    {
        OutputDebugStringA(
            "[TerrainMotion] Debug Shader Load Failed!\n"
        );
    }
    else
    {
        OutputDebugStringA(
            "[TerrainMotion] Debug Shader Loaded!\n"
        );
    }

    // ==========================
    // Terrain Motion Blur Shader
    // ==========================

    Microsoft::WRL::ComPtr<ID3DBlob>
        terrainBlurBlob;

    HRESULT hrTerrainBlur = D3DReadFileToBlob(
        L"Assets/Shaders/TerrainMotionBlurPS.cso",
        terrainBlurBlob.GetAddressOf()
    );

    if (SUCCEEDED(hrTerrainBlur))
    {
        hrTerrainBlur = device->CreatePixelShader(
            terrainBlurBlob->GetBufferPointer(),
            terrainBlurBlob->GetBufferSize(),
            nullptr,
            m_terrainMotionBlurPS.GetAddressOf()
        );
    }

    if (FAILED(hrTerrainBlur))
    {
        OutputDebugStringA(
            "[TerrainMotionBlur] Shader Load Failed!\n"
        );
    }
    else
    {
        OutputDebugStringA(
            "[TerrainMotionBlur] Shader Loaded!\n"
        );
    }


    // ==========================
    // Terrain Motion Blur Constant Buffer
    // ==========================

    D3D11_BUFFER_DESC terrainBlurDesc{};

    terrainBlurDesc.ByteWidth =
        sizeof(TerrainMotionBlurConstants);

    terrainBlurDesc.Usage =
        D3D11_USAGE_DEFAULT;

    terrainBlurDesc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;

    HRESULT hrTerrainBlurCB = device->CreateBuffer(
        &terrainBlurDesc,
        nullptr,
        m_terrainMotionBlurCB.GetAddressOf()
    );

    if (FAILED(hrTerrainBlurCB))
    {
        OutputDebugStringA(
            "[TerrainMotionBlur] Buffer Create Failed!\n"
        );
    }
    else
    {
        OutputDebugStringA(
            "[TerrainMotionBlur] Buffer Create Success!\n"
        );
    }


}

// Allocate all memory resources that change on a window SizeChanged event.
void Game::CreateWindowSizeDependentResources()
{
    const auto size = m_deviceResources->GetOutputSize();
    auto device = m_deviceResources->GetD3DDevice();

    m_previousRenderTime = {};

    // ==========================
    // Scene Render Texture
    // ==========================

    // Resize時の古いResourceを破棄
    m_sceneSRV.Reset();
    m_sceneRTV.Reset();
    m_sceneTexture.Reset();
    m_heatSourceSRV.Reset();
    m_heatSourceTexture.Reset();
    m_terrainMotionSRV.Reset();
    m_terrainMotionRTV.Reset();
    m_terrainMotionTexture.Reset();

    D3D11_TEXTURE2D_DESC textureDesc{};

    textureDesc.Width =
        static_cast<UINT>(
            size.right
            );

    textureDesc.Height =
        static_cast<UINT>(
            size.bottom
            );

    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;

    textureDesc.Format =
        DXGI_FORMAT_R16G16B16A16_FLOAT;

    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;

    textureDesc.Usage =
        D3D11_USAGE_DEFAULT;

    textureDesc.BindFlags =
        D3D11_BIND_RENDER_TARGET
        | D3D11_BIND_SHADER_RESOURCE;


    HRESULT hr =
        device->CreateTexture2D(
            &textureDesc,
            nullptr,
            m_sceneTexture.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "Scene Texture Create Failed!\n"
        );

        return;
    }

    hr =
        device->CreateRenderTargetView(
            m_sceneTexture.Get(),
            nullptr,
            m_sceneRTV.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "Scene RTV Create Failed!\n"
        );

        return;
    }

    hr =
        device->CreateShaderResourceView(
            m_sceneTexture.Get(),
            nullptr,
            m_sceneSRV.GetAddressOf()
        );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "Scene SRV Create Failed!\n"
        );

        return;
    }

    // ==========================
    // Heat Distortion Source
    // ==========================

    D3D11_TEXTURE2D_DESC heatDesc = textureDesc;

    heatDesc.BindFlags =
        D3D11_BIND_SHADER_RESOURCE;

    HRESULT hrHeat = device->CreateTexture2D(
        &heatDesc,
        nullptr,
        m_heatSourceTexture.GetAddressOf()
    );

    if (FAILED(hrHeat))
    {
        OutputDebugStringA(
            "Heat Source Texture Create Failed!\n"
        );
        return;
    }

    hrHeat = device->CreateShaderResourceView(
        m_heatSourceTexture.Get(),
        nullptr,
        m_heatSourceSRV.GetAddressOf()
    );

    if (FAILED(hrHeat))
    {
        OutputDebugStringA(
            "Heat Source SRV Create Failed!\n"
        );
        return;
    }


    OutputDebugStringA(
        "Scene Render Texture Create Success!\n"
    );


    // ==========================
    // Terrain Motion Texture
    // ==========================

    D3D11_TEXTURE2D_DESC motionDesc = textureDesc;

    motionDesc.Format =
        DXGI_FORMAT_R16G16B16A16_FLOAT;

    motionDesc.BindFlags =
        D3D11_BIND_RENDER_TARGET |
        D3D11_BIND_SHADER_RESOURCE;

    // Texture
    HRESULT hrMotion = device->CreateTexture2D(
        &motionDesc,
        nullptr,
        m_terrainMotionTexture.GetAddressOf()
    );

    // RTV
    if (SUCCEEDED(hrMotion))
    {
        hrMotion = device->CreateRenderTargetView(
            m_terrainMotionTexture.Get(),
            nullptr,
            m_terrainMotionRTV.GetAddressOf()
        );
    }

    // SRV
    if (SUCCEEDED(hrMotion))
    {
        hrMotion = device->CreateShaderResourceView(
            m_terrainMotionTexture.Get(),
            nullptr,
            m_terrainMotionSRV.GetAddressOf()
        );
    }

    if (FAILED(hrMotion))
    {
        OutputDebugStringA(
            "[TerrainMotion] Texture Create Failed!\n"
        );

        m_terrainMotionSRV.Reset();
        m_terrainMotionRTV.Reset();
        m_terrainMotionTexture.Reset();
    }
    else
    {
        OutputDebugStringA(
            "[TerrainMotion] Texture Create Success!\n"
        );
    }


    float aspectRatio = static_cast<float>(size.right) / static_cast<float>(size.bottom);

    // プロジェクション行列（画角・アスペクト比設定）
    m_proj = Matrix::CreatePerspectiveFieldOfView(
        XMConvertToRadians(45.0f),
        aspectRatio,
        0.1f,
        1000.0f
    );

    // 各シーンに渡すデフォルトのビュー行列
    m_view = Matrix::CreateLookAt(
        Vector3(0.0f, 2.0f, -10.0f),
        Vector3::Zero,
        Vector3::UnitY
    );
}

void Game::OnDeviceLost()
{
    m_atmosphereRenderer.Release();
    m_states.reset();
    m_spriteBatch.reset();
    m_skyGradientSRV.Reset();
    m_fadeSRV.Reset();
    m_heatSourceSRV.Reset();
    m_heatSourceTexture.Reset();
    m_speedBlurPS.Reset();
    m_speedBlurCB.Reset();
    m_terrainMotionSRV.Reset();
    m_terrainMotionRTV.Reset();
    m_terrainMotionTexture.Reset();
    m_terrainMotionDebugPS.Reset();
    m_terrainMotionBlurPS.Reset();
    m_terrainMotionBlurCB.Reset();
    m_previousRenderTime = {};
}

void Game::OnDeviceRestored()
{
    CreateDeviceDependentResources();
    CreateWindowSizeDependentResources();
}
#pragma endregion