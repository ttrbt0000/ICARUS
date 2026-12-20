#include "pch.h"
#include "TitleScene.h"
#include "../../Rendering/Aircraft/AircraftRender.h"
#include "../../Rendering/Terrain/TerrainRender.h"
#include "../../Rendering/SceneShadow/SceneShadowRender.h"
#include "../../Rendering/Atmosphere/AtmosphereLighting.h"


#include "../../Config/FlightTuning.h"
#include "../../../Framework/Graphics/Model/ModelRenderer.h"
#include "../../../Framework/Input/InputManager.h"

#include <WICTextureLoader.h>
#include <cmath>
#include <algorithm>
#include <limits>

using namespace DirectX;
using namespace DirectX::SimpleMath;

void TitleScene::Init(ID3D11Device* device)
{
    m_hasPreviousTerrainCameraPosition = false;
    m_titleUiTime = 0.0f;
    m_titleUiAlpha = 1.0f;
    m_startPhase = StartPhase::Idle;
    m_departureElapsed = 0.0f;
    m_cruiseSpeed = TitleFlightSpeed;
    m_usesLegacyStartPrompt = false;

    HRESULT hr = DirectX::CreateWICTextureFromFile(
        device,
        L"Assets/Textures/UI/Title/TitleLogo.png",
        nullptr,
        m_titleLogoTexture.ReleaseAndGetAddressOf());
    if (FAILED(hr))
    {
        OutputDebugStringA("[Title] TitleLogo Texture Load Failed!\n");
    }

    hr = DirectX::CreateWICTextureFromFile(
        device,
        L"Assets/Textures/UI/Title/TitleStartPrompt.png",
        nullptr,
        m_pressSpaceTexture.ReleaseAndGetAddressOf());
    if (FAILED(hr))
    {
        // Keep the old start prompt as a fallback.
        m_usesLegacyStartPrompt = true;
        hr = DirectX::CreateWICTextureFromFile(
            device,
            L"Assets/Textures/UI/Title/PressSpace.png",
            nullptr,
            m_pressSpaceTexture.ReleaseAndGetAddressOf());
        if (FAILED(hr))
        {
            OutputDebugStringA("[Title] Start Prompt Texture Load Failed!\n");
        }
    }


    // =========================
    // Title Aircraft Model
    // =========================

    m_titleAircraftModel =
        std::make_unique<Model>();

    if (!AircraftRender::LoadModel(*m_titleAircraftModel, device))
    {
        OutputDebugStringA(
            "[Title] Aircraft Model Load Failed!\n"
        );

        m_titleAircraftModel.reset();
    }


    // =========================
    // Title Terrain Initialize
    // =========================

    // GameSceneと同じStage設定を使用する
    constexpr Stage::StageId stageId =
        Stage::StageId::Stage01;

    m_stage.SelectStage(stageId);

    const auto& terrainSettings =
        m_stage.GetTerrainSettings();

    TerrainRender::LoadTextures(
        device,
        terrainSettings,
        m_terrainRockTexture,
        m_terrainGroundTexture
    );

    m_titleTerrainModel.reset();

    if (m_titleTerrain.LoadFromFile(terrainSettings.heightmapPath))
    {
        m_titleTerrain.GenerateMesh(
            terrainSettings.gridResolution,
            terrainSettings.worldSize,
            terrainSettings.heightScale
        );

        m_titleTerrainModel = TerrainRender::CreateModel(
            device,
            m_titleTerrain,
            &m_terrainLocalBounds
        );
    }
    else
    {
        OutputDebugStringA("[Title] Terrain Load Failed!\n");
    }

    // =========================
    // Title Aircraft / Camera Initialize
    // =========================

    m_cruiseYaw = 0.0f;
    m_cruiseTargetYaw = 0.0f;
    m_cruiseYawRate = 0.0f;
    m_turnRampTime = 0.0f;
    m_headingCheckTimer = 0.0f;
    m_cruiseAltitude = FallbackFlightHeight;
    m_cruisePitch = 0.0f;
    m_cruiseBank = 0.0f;
    m_cruiseBankVelocity = 0.0f;
    m_cruiseMotionTime = 0.0f;
    m_cruiseVerticalSpeed = 0.0f;

    Vector3 startPosition(0.0f, FallbackFlightHeight, 0.0f);
    float targetAltitude = 0.0f;
    float minimumAltitude = 0.0f;

    float routeRisk = 0.0f;
    if (EvaluateCruiseRoute(startPosition, m_cruiseTargetYaw,
        targetAltitude, minimumAltitude, routeRisk))
    {
        m_cruiseAltitude = std::max(targetAltitude, minimumAltitude);
    }

    startPosition.y = m_cruiseAltitude;
    m_titleAircraft.Initialize(
        startPosition,
        Quaternion::Identity,
        TitleFlightSpeed,
        100
    );

    m_cinematicCamera.Init(
        FlightTuning::Screen::Width,
        FlightTuning::Screen::Height
    );

    // Start the continuous orbit from the rear-quarter view.
    m_cinematicCamera.SetOrbitAndFixedShot(
        startPosition + Vector3(8.0f, 3.0f, -10.0f),
        startPosition,
        OrbitSeconds
    );
    m_cinematicCamera.SetMode(CinematicCamera::Mode::Orbit);

    // =========================
    // Aircraft Effects
    // =========================

    m_titleEffects =
        std::make_unique<AircraftEffectRenderer>();

    if (!m_titleEffects->Initialize(device))
    {
        OutputDebugStringA(
            "[Title] Aircraft Effects Init Failed!\n"
        );

        m_titleEffects.reset();
    }

    m_shadowMap = SceneShadowRender::Create(device);

    InputManager::Instance().SetMouseModeAbsolute();
}

// Start gently, then ease toward the maximum turn rate. The heading
// error also reduces the requested rate as the target heading approaches.
float TitleScene::CalculateDesiredYawRate(float targetYaw, float yaw, float turnRampTime)
{
    const float t = std::clamp(turnRampTime / TurnRampSeconds, 0.0f, 1.0f);
    const float ramp = t * t * (3.0f - 2.0f * t);
    const float rateLimit = XMConvertToRadians(
        InitialTurnDegreesPerSecond +
        (MaxTurnDegreesPerSecond - InitialTurnDegreesPerSecond) * ramp);
    const float error = XMScalarModAngle(targetYaw - yaw);
    return std::clamp(error * 2.0f, -rateLimit, rateLimit);
}

// Use the same heading controller for actual flight and route prediction.
void TitleScene::AdvanceHeading(float targetYaw, float dt, float& yaw,
    float& yawRate, float& turnRampTime)
{
    const float error = XMScalarModAngle(targetYaw - yaw);
    const float settle = XMConvertToRadians(0.5f);
    if ((std::abs(error) < settle && std::abs(yawRate) < settle) ||
        (error * yawRate < 0.0f && std::abs(yawRate) > settle))
    {
        turnRampTime = 0.0f;
    }
    else if (std::abs(error) >= settle)
    {
        turnRampTime = std::min(turnRampTime + dt, TurnRampSeconds);
    }

    const float desiredRate = CalculateDesiredYawRate(targetYaw, yaw, turnRampTime);
    const float blend = 1.0f - std::exp(-4.0f * dt);
    yawRate += (desiredRate - yawRate) * blend;
    yaw = XMScalarModAngle(yaw + yawRate * dt);
}

// Query the rendered terrain, including its vertical offset. Predict the
// curved flight path, not a straight ray in the candidate direction.
bool TitleScene::EvaluateCruiseRoute(
    const Vector3& position,
    float targetYaw,
    float& targetAltitude,
    float& minimumAltitude,
    float& routeRisk
) const
{
    if (!m_titleTerrainModel || !m_titleTerrain.IsLoaded())
    {
        return false;
    }

    float nearHeight = std::numeric_limits<float>::lowest();
    for (int z = -2; z <= 2; ++z)
    {
        for (int x = -2; x <= 2; ++x)
        {
            float height = 0.0f;
            if (!m_titleTerrain.GetHeightAtWorld(
                position.x + x * 8.0f, position.z + z * 8.0f, height))
            {
                return false;
            }
            nearHeight = std::max(nearHeight, height + TerrainYOffset);
        }
    }
    minimumAltitude = nearHeight + MinimumClearance;
    targetAltitude = nearHeight + TargetClearance;
    routeRisk = 0.0f;

    constexpr int sampleCount = 120;
    const float sampleDt = LookAheadSeconds / sampleCount;
    Vector3 predicted = position;
    float yaw = m_cruiseYaw;
    float yawRate = m_cruiseYawRate;
    float turnRampTime = m_turnRampTime;
    for (int i = 1; i <= sampleCount; ++i)
    {
        const float oldYaw = yaw;
        AdvanceHeading(targetYaw, sampleDt, yaw, yawRate, turnRampTime);
        const float midYaw = oldYaw + XMScalarModAngle(yaw - oldYaw) * 0.5f;
        predicted.x += std::sin(midYaw) * m_cruiseSpeed * sampleDt;
        predicted.z += std::cos(midYaw) * m_cruiseSpeed * sampleDt;
        const float distance = m_cruiseSpeed * sampleDt * i;
        for (int side = -2; side <= 2; ++side)
        {
            const float offset = side * 8.0f;
            float height = 0.0f;
            if (!m_titleTerrain.GetHeightAtWorld(
                predicted.x + std::cos(yaw) * offset,
                predicted.z - std::sin(yaw) * offset, height))
            {
                return false;
            }
            height += TerrainYOffset;
            routeRisk = std::max(routeRisk, height + RouteClearance - position.y);
            // The longer look-ahead is for early turns, not early climbs.
            if (sampleDt * i <= AltitudeLookAheadSeconds + 0.0001f)
            {
                targetAltitude = std::max(targetAltitude,
                    height + TargetClearance - distance * 0.045f);
            }
        }
    }
    return true;
}

// =========================
// Window Resize
// =========================

void TitleScene::OnWindowSizeChanged(
    int width,
    int height
)
{
    if (width <= 0 || height <= 0)
    {
        return;
    }

    m_cinematicCamera.OnWindowSizeChanged(
        static_cast<float>(width),
        static_cast<float>(height)
    );

    // Terrain Motionの前フレーム情報をリセット
    m_hasPreviousTerrainCameraPosition = false;
}

void TitleScene::SelectCruiseHeading(const Vector3& position)
{
    float targetAltitude = 0.0f;
    float minimumAltitude = 0.0f;
    float risk = 0.0f;
    if (!EvaluateCruiseRoute(position, m_cruiseTargetYaw,
        targetAltitude, minimumAltitude, risk) || risk <= 0.0f)
    {
        // Keep the existing heading when its flight corridor is clear.
        return;
    }

    float bestYaw = m_cruiseTargetYaw;
    float bestScore = risk;
    // Prefer a modest turn and keep the current turn direction when possible.
    const float currentTurn = XMScalarModAngle(m_cruiseTargetYaw - m_cruiseYaw);
    constexpr float offsets[] = { -25.0f, 25.0f, -50.0f, 50.0f };
    for (float offset : offsets)
    {
        const float candidate = XMScalarModAngle(m_cruiseYaw + XMConvertToRadians(offset));
        float candidateRisk = 0.0f;
        if (!EvaluateCruiseRoute(position, candidate,
            targetAltitude, minimumAltitude, candidateRisk))
        {
            continue;
        }
        const float change = std::abs(XMConvertToDegrees(
            XMScalarModAngle(candidate - m_cruiseTargetYaw)));
        const float reversalPenalty = std::abs(currentTurn) > XMConvertToRadians(5.0f)
            && currentTurn * offset < 0.0f ? 12.0f : 0.0f;
        const float score = candidateRisk + change * 0.12f + reversalPenalty;
        if (score < bestScore)
        {
            bestScore = score;
            bestYaw = candidate;
        }
    }
    m_cruiseTargetYaw = bestYaw;
}

#ifdef _DEBUG
void TitleScene::UpdateCameraDebugInput()
{
    using Mode = CinematicCamera::Mode;
    auto& input = InputManager::Instance();
    Mode mode = m_cinematicCamera.GetMode();

    if (input.IsKeyTriggered(Keyboard::Keys::O) ||
        input.IsKeyTriggered(Keyboard::Keys::F4))
        mode = Mode::Orbit;
    else if (input.IsKeyTriggered(Keyboard::Keys::F1))
        mode = Mode::Fixed;
    else if (input.IsKeyTriggered(Keyboard::Keys::F2))
        mode = Mode::Side;
    else if (input.IsKeyTriggered(Keyboard::Keys::F3))
        mode = Mode::FrontQuarter;

    if (m_cinematicCamera.GetMode() != mode)
    {
        m_cinematicCamera.SetMode(mode);
        m_hasPreviousTerrainCameraPosition = false;
    }
}
#endif

void TitleScene::Update(float dt)
{
    // =========================
    // Terrain-aware cruise
    // =========================

    const float flightDt = std::clamp(dt, 0.0f, 0.1f);
    m_titleUiTime = std::fmod(m_titleUiTime + flightDt, 3.0f);
    if (m_startPhase != StartPhase::Idle)
    {
        m_titleUiAlpha = std::max(0.0f,
            m_titleUiAlpha - flightDt / TitleUiFadeSeconds);
    }
    if (m_startPhase == StartPhase::Departing || m_startPhase == StartPhase::FadeRequested)
    {
        m_departureElapsed += flightDt;
        const float t = std::clamp(m_departureElapsed / DepartureAccelerationSeconds, 0.0f, 1.0f);
        const float blend = t * t * (3.0f - 2.0f * t);
        m_cruiseSpeed = TitleFlightSpeed + (DepartureSpeed - TitleFlightSpeed) * blend;
    }
    Vector3 aircraftPosition = m_titleAircraft.GetPosition();

    if (flightDt > 0.0f)
    {
        m_cruiseMotionTime = std::fmod(m_cruiseMotionTime + flightDt, 77.0f);
        m_headingCheckTimer -= flightDt;
        if (m_headingCheckTimer <= 0.0f)
        {
            SelectCruiseHeading(aircraftPosition);
            m_headingCheckTimer = HeadingCheckInterval;
        }

        const float oldYaw = m_cruiseYaw;
        AdvanceHeading(m_cruiseTargetYaw, flightDt, m_cruiseYaw,
            m_cruiseYawRate, m_turnRampTime);
        const float midYaw = oldYaw + XMScalarModAngle(m_cruiseYaw - oldYaw) * 0.5f;
        aircraftPosition.x += std::sin(midYaw) * m_cruiseSpeed * flightDt;
        aircraftPosition.z += std::cos(midYaw) * m_cruiseSpeed * flightDt;

        // Hold altitude unless terrain clearance requires a climb, or
        // the aircraft is well above the target corridor for descent.
        float targetAltitude = 0.0f;
        float minimumAltitude = 0.0f;
        float desiredVerticalSpeed = 0.0f;
        float routeRisk = 0.0f;
        const bool hasTerrain = EvaluateCruiseRoute(
            aircraftPosition, m_cruiseTargetYaw, targetAltitude, minimumAltitude, routeRisk);
        if (hasTerrain)
        {
            const float error = targetAltitude - m_cruiseAltitude;
            if ((routeRisk > 0.0f && error > 0.0f) ||
                m_cruiseAltitude < minimumAltitude + 5.0f)
            {
                const float climbError = std::max(error,
                    minimumAltitude + 5.0f - m_cruiseAltitude);
                desiredVerticalSpeed = std::clamp(climbError * 0.35f, 0.0f, MaxClimbSpeed);
            }
            else if (error < -AltitudeDeadband)
            {
                desiredVerticalSpeed = std::max(
                    (error + AltitudeDeadband) * 0.15f, -MaxDescentSpeed);
            }
        }

        const float blend = 1.0f - std::exp(-VerticalResponse * flightDt);
        m_cruiseVerticalSpeed += (desiredVerticalSpeed - m_cruiseVerticalSpeed) * blend;
        m_cruiseAltitude += m_cruiseVerticalSpeed * flightDt;

        // Emergency clearance correction only; not normal altitude control.
        if (hasTerrain && m_cruiseAltitude < minimumAltitude)
        {
            m_cruiseAltitude = minimumAltitude;
            m_cruiseVerticalSpeed = std::max(m_cruiseVerticalSpeed, 0.0f);
        }

        const float maxPitch = XMConvertToRadians(4.0f);
        const float targetPitch = std::clamp(
            -std::atan2(m_cruiseVerticalSpeed, m_cruiseSpeed), -maxPitch, maxPitch);
        m_cruisePitch += (targetPitch - m_cruisePitch) * blend;
    }

    const float yaw = m_cruiseYaw;
    const float maxRate = XMConvertToRadians(MaxTurnDegreesPerSecond);
    // Anticipate only the ramp-limited turn request, not an abrupt maximum.
    const float desiredYawRate = CalculateDesiredYawRate(
        m_cruiseTargetYaw, yaw, m_turnRampTime);
    const float bankYawRate = m_cruiseYawRate * (1.0f - BankAnticipation)
        + desiredYawRate * BankAnticipation;
    const float maxBank = XMConvertToRadians(MaxBankDegrees);
    const float targetTurnBank = -maxBank
        * std::clamp(bankYawRate / maxRate, -1.0f, 1.0f);

    // Presentation G from horizontal centripetal acceleration.
    const float turnG = m_cruiseSpeed * m_cruiseYawRate / 9.81f;
    const float gLoad = std::sqrt(1.0f + turnG * turnG);
    const Vector3 velocity(
        std::sin(yaw) * m_cruiseSpeed,
        m_cruiseVerticalSpeed,
        std::cos(yaw) * m_cruiseSpeed);

    // Gentle attitude corrections while cruising; fade out during turns.
    const float idleWeight = 1.0f - std::clamp(
        std::abs(m_cruiseYawRate) / XMConvertToRadians(6.0f), 0.0f, 1.0f);
    const float idleBank = XMConvertToRadians(CruiseIdleBankDegrees)
        * std::sin(m_cruiseMotionTime * XM_2PI / 7.0f) * idleWeight;
    const float idlePitch = XMConvertToRadians(CruiseIdlePitchDegrees)
        * std::sin(m_cruiseMotionTime * XM_2PI / 11.0f) * idleWeight;
    const float targetBank = std::clamp(targetTurnBank + idleBank, -maxBank, maxBank);

    // Exact critically damped spring step for a constant target over dt.
    // Both angle and angular velocity remain continuous at heading changes.
    if (flightDt > 0.0f)
    {
        const float error = m_cruiseBank - targetBank;
        const float temp = (m_cruiseBankVelocity + BankResponse * error) * flightDt;
        const float decay = std::exp(-BankResponse * flightDt);
        m_cruiseBank = targetBank + (error + temp) * decay;
        m_cruiseBankVelocity = (m_cruiseBankVelocity - BankResponse * temp) * decay;

        // Keep the presentation within its configured maximum bank.
        if (m_cruiseBank > maxBank || m_cruiseBank < -maxBank)
        {
            m_cruiseBank = std::clamp(m_cruiseBank, -maxBank, maxBank);
            m_cruiseBankVelocity = 0.0f;
        }
    }
    const float visualBank = m_cruiseBank;

    const Matrix aircraftMatrix = Matrix::CreateRotationZ(visualBank)
        * Matrix::CreateRotationX(m_cruisePitch + idlePitch)
        * Matrix::CreateRotationY(yaw);

    aircraftPosition.y = m_cruiseAltitude;
    m_titleAircraft.SetScriptedFlightState(
        aircraftPosition, Quaternion::CreateFromRotationMatrix(aircraftMatrix),
        velocity, visualBank, gLoad);

#ifdef _DEBUG
    if (m_startPhase == StartPhase::Idle)
    {
        UpdateCameraDebugInput();
    }
#endif

    // Follow the actual cruise heading, not the planned avoidance heading.
    m_cinematicCamera.SetTargetPosition(aircraftPosition);
    m_cinematicCamera.SetTargetHeading(m_cruiseYaw);
    // Use the actual turn rate, not the planned turn or decorative bank.
    m_cinematicCamera.SetTurnAmount(
        std::abs(m_cruiseYawRate) /
        XMConvertToRadians(MaxTurnDegreesPerSecond));
    m_cinematicCamera.Update(flightDt);

    // =========================
    // Aircraft Effects Update
    // =========================

    if (m_titleEffects && flightDt > 0.0f)
    {
        m_titleEffects->Update(flightDt, m_titleAircraft);
    }


    // =========================
    // Scene Transition
    // =========================

    UpdateStartSequence();
}

void TitleScene::UpdateStartSequence()
{
    if (m_startPhase == StartPhase::Idle)
    {
        auto& input = InputManager::Instance();
        if (!input.IsKeyTriggered(Keyboard::Keys::Space) &&
            !input.IsKeyTriggered(Keyboard::Keys::Enter))
        {
            return;
        }
        m_startPhase = StartPhase::Preparing;
        m_cinematicCamera.PrepareDeparture();
    }

    if (m_startPhase == StartPhase::Preparing &&
        m_cinematicCamera.IsDepartureReady())
    {
        m_cinematicCamera.BeginDeparture();
        m_departureElapsed = 0.0f;
        m_startPhase = StartPhase::Departing;
    }
    else if (m_startPhase == StartPhase::Departing &&
        m_departureElapsed >= DepartureBeforeFadeSeconds)
    {
        m_startPhase = StartPhase::FadeRequested;
        SceneManager::Instance().ChangeScene(SceneManager::SceneType::Game);
    }
}

// =========================
// Render Camera
// =========================

bool TitleScene::TryGetRenderCamera(
    Matrix& view,
    Matrix& projection,
    Vector3& position
) const
{
    view = m_cinematicCamera.GetViewMatrix();

    projection = m_cinematicCamera.GetProjMatrix();

    position = m_cinematicCamera.GetPosition();

    return true;
}

// =========================
// Title Scene 3D Draw
// =========================

void TitleScene::Draw(
    ID3D11DeviceContext* context,
    ModelRenderer* modelRenderer,
    DirectX::CommonStates* states,
    const Matrix& /*view*/,
    const Matrix& /*proj*/
)
{
    // Read the main viewport before the shadow pass changes it.
    if (context)
    {
        D3D11_VIEWPORT viewport{};
        UINT count = 1;
        context->RSGetViewports(&count, &viewport);
        if (count > 0 && viewport.Width > 0.0f && viewport.Height > 0.0f)
        {
            m_uiViewportWidth = viewport.Width;
            m_uiViewportHeight = viewport.Height;
            m_uiViewportX = viewport.TopLeftX;
            m_uiViewportY = viewport.TopLeftY;
        }
    }

    // =========================
    // Camera Matrices
    // =========================

    const Matrix& camView =
        m_cinematicCamera.GetViewMatrix();

    const Matrix& camProj =
        m_cinematicCamera.GetProjMatrix();

    // =========================
    // Lighting
    // =========================

    const Vector3 cameraPosition =
        m_cinematicCamera.GetPosition();

    const Vector3 terrainCenter =
        (m_startPhase == StartPhase::Departing || m_startPhase == StartPhase::FadeRequested)
        ? cameraPosition : m_titleAircraft.GetPosition();

    const Vector3 lightDirection =
        AtmosphereLighting::GetLightDirection();

    if (modelRenderer)
    {
        modelRenderer->SetLight(
            lightDirection,
            FlightTuning::Lighting::ModelLightIntensity,
            AtmosphereLighting::GetSunLightColor(),
            FlightTuning::Lighting::ModelAmbientStrength
        );

        // Update camera position every frame.
        modelRenderer->SetCameraPosition(
            cameraPosition
        );

        // Reset terrain motion state.
        modelRenderer->DisableTerrainMotionDebug();
    }

    // =========================
    // Shared CSM Shadow Pass
    // =========================

    const bool shadowReady = SceneShadowRender::Render(
        m_shadowMap.get(), context, modelRenderer, states,
        camView, camProj, lightDirection,
        [&](const CascadeLightMatrices& matrices, float cullingMargin)
        {
            if (m_titleTerrainModel)
            {
                SceneShadowRender::DrawTerrainDepth(
                    context, modelRenderer, *m_titleTerrainModel,
                    m_titleTerrain, m_terrainLocalBounds,
                    terrainCenter,
                    TerrainYOffset, matrices, cullingMargin);
            }

            if (m_titleAircraftModel)
            {
                const Matrix correction =
                    AircraftRender::CreateModelCorrection(*m_titleAircraftModel);
                SceneShadowRender::DrawAircraftDepth(
                    context, modelRenderer, *m_titleAircraftModel,
                    correction, m_titleAircraft, matrices);
            }
        });

    SceneShadowRender::Bind(modelRenderer,
        shadowReady ? m_shadowMap.get() : nullptr);

    BaseScene::Draw(
        context,
        modelRenderer,
        states,
        camView,
        camProj
    );

    if (!context || !modelRenderer || !states)
    {
        m_hasPreviousTerrainCameraPosition = false;
        SceneShadowRender::Clear(context, modelRenderer);
        return;
    }


    // =========================
    // Title Terrain Draw
    // =========================

    if (m_titleTerrainModel)
    {
        // Same translation-only motion vectors as GameScene. Using the
        // current rotation and projection avoids blur caused by camera turns.
        const Vector3 cameraMovement = m_hasPreviousTerrainCameraPosition
            ? cameraPosition - m_previousTerrainCameraPosition
            : Vector3::Zero;
        const Matrix currentViewProjection = camView * camProj;
        const Matrix previousTranslationViewProjection =
            Matrix::CreateTranslation(cameraMovement * TerrainMotionScale)
            * camView * camProj;

        modelRenderer->SetTerrainMotionDebug(
            currentViewProjection, previousTranslationViewProjection);

        TerrainRender::DrawTiles(
            context,
            modelRenderer,
            states,
            *m_titleTerrainModel,
            m_titleTerrain,
            m_stage.GetTerrainSettings(),
            m_terrainRockTexture.Get(),
            m_terrainGroundTexture.Get(),
            terrainCenter,
            camView,
            camProj,
            TerrainYOffset
        );

        modelRenderer->DisableTerrainMotionDebug();
        m_previousTerrainCameraPosition = cameraPosition;
        m_hasPreviousTerrainCameraPosition = true;
    }
    else
    {
        m_hasPreviousTerrainCameraPosition = false;
    }

    if (!m_titleAircraftModel)
    {
        SceneShadowRender::Clear(context, modelRenderer);
        return;
    }


    // =========================
    // Aircraft World Matrix
    // =========================

    const Matrix modelCorrection =
        AircraftRender::CreateModelCorrection(*m_titleAircraftModel);


    // =========================
    // Aircraft World Matrix
    // =========================


    const Matrix world =
        AircraftRender::CreateWorldMatrix(modelCorrection, m_titleAircraft);


    // =========================
    // Aircraft Draw
    // =========================

    modelRenderer->Draw(
        context,
        *m_titleAircraftModel,
        world,
        camView,
        camProj,
        states->LinearWrap(),
        1.0f
    );


    // =========================
    // Title Aircraft Effects
    // =========================

    if (m_titleEffects)
    {
        // Thruster Glow
        m_titleEffects->DrawGlow(
            context,
            m_titleAircraft,
            cameraPosition,
            camView,
            camProj,
            states
        );

        // Wingtip Vapor (same draw API as GameScene).
        m_titleEffects->DrawWingtipVapor(
            context,
            cameraPosition,
            camView,
            camProj,
            states
        );

        // Thruster Flame
        //m_titleEffects->DrawFlame(
        //    context,
        //    m_titleAircraft,
        //    cameraPosition,
        //    camView,
        //    camProj,
        //    states
        //);
    }

    SceneShadowRender::Clear(context, modelRenderer);
}


void TitleScene::DrawSprite(
    DirectX::SpriteBatch* spriteBatch
)
{
    if (!spriteBatch || m_titleUiAlpha <= 0.0f)
    {
        return;
    }

    // Fit the design coordinates into the current viewport without stretching.
    const float uiScale = std::min(
        m_uiViewportWidth / 1280.0f,
        m_uiViewportHeight / 720.0f);
    const Vector2 uiOrigin(
        m_uiViewportX + (m_uiViewportWidth - 1280.0f * uiScale) * 0.5f,
        m_uiViewportY + (m_uiViewportHeight - 720.0f * uiScale) * 0.5f);

    if (m_titleLogoTexture)
    {
        spriteBatch->Draw(
            m_titleLogoTexture.Get(),
            uiOrigin + Vector2(56.0f, 44.0f) * uiScale,
            nullptr,
            XMVectorSet(1.0f, 1.0f, 1.0f, m_titleUiAlpha),
            0.0f,
            Vector2::Zero,
            0.5f * uiScale);
    }

    if (m_pressSpaceTexture)
    {
        // Slow pulse, never fully invisible. SpriteBatch uses straight alpha.
        const float pulse = 0.5f + 0.5f * std::cos(m_titleUiTime * XM_2PI / 3.0f);
        const float alpha = (0.20f + 0.80f * pulse) * m_titleUiAlpha;
        const Vector2 origin = m_usesLegacyStartPrompt
            ? Vector2(211.0f, 20.0f)
            : Vector2(384.0f, 44.0f);
        const float textureScale = m_usesLegacyStartPrompt ? 1.0f : 0.5f;
        spriteBatch->Draw(
            m_pressSpaceTexture.Get(),
            uiOrigin + Vector2(640.0f, 636.0f) * uiScale,
            nullptr,
            XMVectorSet(1.0f, 1.0f, 1.0f, alpha),
            0.0f,
            origin,
            textureScale * uiScale);
    }
}


// =========================
// Title Heat Distortion Draw
// =========================


void TitleScene::DrawHeatDistortion(
    ID3D11DeviceContext* context,
    ID3D11ShaderResourceView* sceneTexture,
    DirectX::CommonStates* states
)
{
    if (!m_titleEffects ||
        !context ||
        !sceneTexture ||
        !states)
    {
        return;
    }

    m_titleEffects->DrawHeatDistortion(
        context,
        sceneTexture,
        m_titleAircraft,
        m_cinematicCamera.GetPosition(),
        m_cinematicCamera.GetViewMatrix(),
        m_cinematicCamera.GetProjMatrix(),
        states
    );
}

