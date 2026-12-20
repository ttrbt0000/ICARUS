//
// Game.h
//

#pragma once

#include "../Framework/Common/DeviceResources.h"
#include "../Framework/Common/StepTimer.h"

// DirectXTK & SimpleMath
#include <CommonStates.h>
#include <SpriteBatch.h>
#include <SimpleMath.h>

#include <memory>
#include <chrono>

#include "../Framework/Graphics/Model/ModelRenderer.h"

#include "Rendering/Atmosphere/AtmosphereRenderer.h"

// A basic game implementation that creates a D3D11 device and
// provides a game loop.
class Game final : public DX::IDeviceNotify
{
public:

    Game() noexcept(false);
    ~Game();

    Game(Game&&) = default;
    Game& operator= (Game&&) = default;

    Game(Game const&) = delete;
    Game& operator= (Game const&) = delete;

    // Initialization and management
    void Initialize(HWND window, int width, int height);

    // Basic game loop
    void Tick();

    // IDeviceNotify
    void OnDeviceLost() override;
    void OnDeviceRestored() override;

    // Messages
    void OnActivated();
    void OnDeactivated();
    void OnSuspending();
    void OnResuming();
    void OnWindowMoved();
    void OnDisplayChange();
    void OnWindowSizeChanged(int width, int height);

    // Properties
    void GetDefaultSize(int& width, int& height) const noexcept;

private:

    void Update(DX::StepTimer const& timer);
    void Render();


    void CreateDeviceDependentResources();
    void CreateWindowSizeDependentResources();

    // Device resources.
    std::unique_ptr<DX::DeviceResources>    m_deviceResources;

    // Rendering loop timer.
    DX::StepTimer                           m_timer;

    // DirectXTK リソース
    std::unique_ptr<DirectX::CommonStates>  m_states;
    std::unique_ptr<DirectX::SpriteBatch>   m_spriteBatch;

    // SceneManagerに渡すデフォルトのカメラ行列
    DirectX::SimpleMath::Matrix             m_view;
    DirectX::SimpleMath::Matrix             m_proj;

    // 画面全体のフェード描画用 1x1 RGBA テクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_fadeSRV;

    std::unique_ptr<ModelRenderer> m_modelRenderer;

    // ==========================
    // Scene Render Texture
    // ==========================

    Microsoft::WRL::ComPtr<ID3D11Texture2D>
        m_sceneTexture;

    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>
        m_sceneRTV;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_sceneSRV;

    // ==========================
    // Terrain Motion Texture
    // ==========================

    Microsoft::WRL::ComPtr<ID3D11Texture2D>
        m_terrainMotionTexture;

    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>
        m_terrainMotionRTV;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_terrainMotionSRV;

    // Heat Distortion Source
    Microsoft::WRL::ComPtr<ID3D11Texture2D>
        m_heatSourceTexture;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_heatSourceSRV;

    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_toneMapPS;
    
    // Atmosphere
    AtmosphereRenderer
        m_atmosphereRenderer;

    // Sky Gradient
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_skyGradientSRV;

    // Speed Blur Pixel Shader
    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_speedBlurPS;

    // Speed Blur Constant Buffer
    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_speedBlurCB;

    // Terrain Motion Debug Shader
    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_terrainMotionDebugPS;

    // Terrain Motion Blur Shader
    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        m_terrainMotionBlurPS;

    // Terrain Motion Blur Constant Buffer
    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_terrainMotionBlurCB;

    // 前回の描画時刻
    std::chrono::steady_clock::time_point
        m_previousRenderTime{};

    // FPS表示を更新した時刻
    double m_lastFPSUpdateTime = 0.0;
};