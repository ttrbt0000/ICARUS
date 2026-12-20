#pragma once
#include "pch.h"
#include "../BaseScene/BaseScene.h"
#include "../../UI/GameHUD/GameHUD.h"
#include "../../World/GameWorld.h"
#include "../../../Framework/Graphics/Model/Model.h"
#include "../../Controllers/Player/PlayerController.h"
#include "../../Rendering/Aircraft/AircraftEffectRenderer.h"
#include "../../Camera/CameraManager.h"
#include "../../../Framework/Graphics/Shadow/ShadowMap.h"

#include <DirectXCollision.h>

class GameScene : public BaseScene
{
public:
    GameScene() = default;
    ~GameScene() override = default;

    // Direct3D デバイスを受け取って初期化（または内部で DeviceResources から取得）
    void Init(ID3D11Device* device) override;
    void Update(float dt) override;

    bool TryGetRenderCamera(
        DirectX::SimpleMath::Matrix& view,
        DirectX::SimpleMath::Matrix& projection,
        DirectX::SimpleMath::Vector3& position
    ) const override;

    void OnWindowSizeChanged(
        int width,
        int height
    ) override;

    // 描画処理（カメラの行列を使って自機を描画）
    void Draw(
        ID3D11DeviceContext* context,
        ModelRenderer* modelRenderer,
        DirectX::CommonStates* states,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& proj
    ) override;

    void DrawSprite(
        DirectX::SpriteBatch* spriteBatch
    ) override;

    void DrawHeatDistortion(
        ID3D11DeviceContext* context,
        ID3D11ShaderResourceView* sceneTexture,
        DirectX::CommonStates* states
    )override;

    float GetSpeedBlurStrength() const;

private:
    bool UpdateGameState();
	void UpdateHUD();

    void DrawThrusterEffects(
        ID3D11DeviceContext* context,
        DirectX::CommonStates* states
    );

    CameraManager m_camera;

    // 現在の画面サイズ
    float m_screenWidth = 1280.0f;
    float m_screenHeight = 720.0f;

    // =========================
    // Terrain Motion Vector
    // =========================

    DirectX::SimpleMath::Vector3
        m_previousTerrainCameraPosition =
        DirectX::SimpleMath::Vector3::Zero;

    bool m_hasPreviousTerrainCameraPosition = false;

    bool m_previousTerrainLookBack = false;

    std::unique_ptr<GameHUD> m_gameHUD;

    std::unique_ptr<GameWorld> m_world;

    // 新しいAircraftの描画テスト用モデル
    std::unique_ptr<Model> m_playerAircraftModel;

    // Player Gun Bullet Model
    std::unique_ptr<Model> m_bulletModel;

    PlayerController m_playerController;

    std::unique_ptr<AircraftEffectRenderer> m_aircraftEffectRenderer;

    // ハイトマップから生成した地形モデル
    std::unique_ptr<Model> m_terrainModel;

    // 地形1タイルのローカル空間AABB
    DirectX::BoundingBox m_terrainLocalBounds{};

	// Shadow Map
	std::unique_ptr<ShadowMap> m_shadowMap;

    // Terrain Rock Texture
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_terrainRockTexture;

    // Terrain Ground Texture
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_terrainGroundTexture;
};