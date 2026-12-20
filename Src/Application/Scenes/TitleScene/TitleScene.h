#pragma once

#include "../BaseScene/BaseScene.h"
#include "../SceneManager.h"

#include "../../Camera/CinematicCamera/CinematicCamera.h"
#include "../../../Framework/Graphics/Model/Model.h"
#include "../../../Framework/Graphics/Shadow/ShadowMap.h"
#include <DirectXCollision.h>

#include "../../World/Aircraft/Aircraft.h"
#include "../../Rendering/Aircraft/AircraftEffectRenderer.h"

#include "../../World/Terrain/HeightmapTerrain.h"
#include "../../World/Stage/Stage.h"

#include <memory>
#include <wrl/client.h>

class TitleScene : public BaseScene
{
public:
    TitleScene() = default;
    ~TitleScene() override = default;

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
    ) override;

private:
    // Title UI (design coordinates: 1280 x 720).
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_titleLogoTexture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_pressSpaceTexture;

    float m_titleUiTime = 0.0f;
    float m_titleUiAlpha = 1.0f;

    enum class StartPhase { Idle, Preparing, Departing, FadeRequested };
    StartPhase m_startPhase = StartPhase::Idle;
    float m_departureElapsed = 0.0f;
    void UpdateStartSequence();
    static constexpr float DepartureSpeed = 300.0f;
    static constexpr float DepartureAccelerationSeconds = 0.65f;
    static constexpr float DepartureBeforeFadeSeconds = 0.65f;
    static constexpr float TitleUiFadeSeconds = 0.25f;
    float m_uiViewportWidth = 1280.0f;
    float m_uiViewportHeight = 720.0f;
    float m_uiViewportX = 0.0f;
    float m_uiViewportY = 0.0f;
    bool m_usesLegacyStartPrompt = false;

    // =========================
    // Cinematic Camera
    // =========================

    CinematicCamera m_cinematicCamera;

    // Fixed shots are retained for development only.
#ifdef _DEBUG
    void UpdateCameraDebugInput();
#endif
    static constexpr float OrbitSeconds = 75.0f;

    // Render-frame history for translation-only terrain motion vectors.
    DirectX::SimpleMath::Vector3 m_previousTerrainCameraPosition{};
    bool m_hasPreviousTerrainCameraPosition = false;

    // =========================
    // Title Aircraft Model
    // =========================

    std::unique_ptr<Model> m_titleAircraftModel;

    // =========================
    // Title Aircraft Animation
    // =========================

    bool EvaluateCruiseRoute(
        const DirectX::SimpleMath::Vector3& position,
        float targetYaw,
        float& targetAltitude,
        float& minimumAltitude,
        float& routeRisk
    ) const;

    void SelectCruiseHeading(const DirectX::SimpleMath::Vector3& position);
    static float CalculateDesiredYawRate(float targetYaw, float yaw, float turnRampTime);
    static void AdvanceHeading(float targetYaw, float dt, float& yaw, float& yawRate, float& turnRampTime);

    float m_cruiseYaw = 0.0f;
    float m_cruiseTargetYaw = 0.0f;
    float m_cruiseYawRate = 0.0f;
    float m_turnRampTime = 0.0f;
    float m_headingCheckTimer = 0.0f;

    float m_cruiseAltitude = 2.0f;
    float m_cruiseVerticalSpeed = 0.0f;
    float m_cruisePitch = 0.0f;
    float m_cruiseBank = 0.0f;
    float m_cruiseBankVelocity = 0.0f;
    float m_cruiseMotionTime = 0.0f;

    static constexpr float TitleFlightSpeed = 220.0f;
    float m_cruiseSpeed = TitleFlightSpeed;
    static constexpr float FallbackFlightHeight = 2.0f;
    static constexpr float MaxTurnDegreesPerSecond = 18.0f;
    static constexpr float HeadingCheckInterval = 0.35f;
    static constexpr float InitialTurnDegreesPerSecond = 3.0f;
    static constexpr float TurnRampSeconds = 1.6f;
    static constexpr float RouteClearance = 40.0f;
    static constexpr float MaxBankDegrees = 55.0f;
    // Critical damping response (per second), not a roll speed limit.
    static constexpr float BankResponse = 4.2f;
    // Anticipate the requested turn without changing the flight path.
    static constexpr float BankAnticipation = 0.25f;
    static constexpr float TargetClearance = 50.0f;
    static constexpr float MinimumClearance = 30.0f;
    // Look farther for horizontal avoidance than for altitude adjustment.
    static constexpr float LookAheadSeconds = 6.0f;
    static constexpr float AltitudeLookAheadSeconds = 4.0f;
    // Title-only attenuation of the camera translation used for motion vectors.
    static constexpr float TerrainMotionScale = 0.35f;
    static constexpr float AltitudeDeadband = 30.0f;
    static constexpr float MaxClimbSpeed = 24.0f;
    static constexpr float MaxDescentSpeed = 7.0f;
    static constexpr float VerticalResponse = 1.0f;

    // Subtle presentation-only attitude motion during straight cruise.
    static constexpr float CruiseIdleBankDegrees = 2.5f;
    static constexpr float CruiseIdlePitchDegrees = 0.6f;

    // =========================
    // Title Terrain
    // =========================

    Stage m_stage;

    HeightmapTerrain m_titleTerrain;

    std::unique_ptr<Model> m_titleTerrainModel;
    static constexpr float TerrainYOffset = -200.0f;
    DirectX::BoundingBox m_terrainLocalBounds{};
    std::unique_ptr<ShadowMap> m_shadowMap;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_terrainRockTexture;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_terrainGroundTexture;

    Aircraft m_titleAircraft;

    std::unique_ptr<AircraftEffectRenderer>
        m_titleEffects;

};
