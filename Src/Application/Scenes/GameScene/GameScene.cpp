#include "pch.h"
#include "GameScene.h"
#include "../../Rendering/Aircraft/AircraftRender.h"
#include "../../Rendering/Terrain/TerrainRender.h"
#include "../../Rendering/SceneShadow/SceneShadowRender.h"
#include "../../../Framework/Input/InputManager.h"
#include "../SceneManager.h"
#include "../../../Framework/Graphics/Model/ModelRenderer.h"
#include "../../Config/FlightTuning.h"
#include "../../Rendering/Atmosphere/AtmosphereLighting.h"
#include "../../DebugTools/DebugSettings.h"

using namespace DirectX;
using namespace DirectX::SimpleMath;

void GameScene::Init(ID3D11Device* device)
{
    m_hasPreviousTerrainCameraPosition = false;
    m_previousTerrainLookBack = false;

    // =========================
    // Stage Selection
    // =========================

    constexpr Stage::StageId stageId =
        Stage::StageId::Stage01;

    // =========================
    // GameWorld Initialize
    // =========================

    m_world = std::make_unique<GameWorld>();

    m_world->Initialize(stageId);

    // =========================
    // Terrain Render Resources
    // =========================

    TerrainRender::LoadTextures(
        device,
        m_world->GetTerrainSettings(),
        m_terrainRockTexture,
        m_terrainGroundTexture
    );

    m_terrainModel = TerrainRender::CreateModel(
        device,
        m_world->GetTerrain(),
        &m_terrainLocalBounds
    );

    // =========================
    // Shadow Map Initialize
    // =========================

    m_shadowMap = SceneShadowRender::Create(device);

    // =========================
    // Aircraft Test Model
    // =========================

    m_playerAircraftModel =
        std::make_unique<Model>();

    if (!AircraftRender::LoadModel(*m_playerAircraftModel, device))
    {
        OutputDebugStringA(
            "Aircraft Test Model Load Failed!\n"
        );

        m_playerAircraftModel.reset();
    }

    // =========================
    // Bullet Model
    // =========================

    m_bulletModel =
        std::make_unique<Model>();

    if (!m_bulletModel->Load(
        device,
        "Assets/Models/Bullet/Bullet.fbx"
    ))
    {
        OutputDebugStringA(
            "Bullet Model Load Failed!\n"
        );

        m_bulletModel.reset();
    }

    m_aircraftEffectRenderer =
        std::make_unique<AircraftEffectRenderer>();

    if (!m_aircraftEffectRenderer->Initialize(device))
    {
        OutputDebugStringA(
            "AircraftEffectRenderer Initialize Failed!\n"
        );

        m_aircraftEffectRenderer.reset();
    }


	// GameHUD
    m_gameHUD =
        std::make_unique<GameHUD>();

    m_gameHUD->Init(device);


    m_camera.Init(
        FlightTuning::Screen::Width,
        FlightTuning::Screen::Height
    );

    // =========================
    // ChaseCamera Initial Position
    // =========================

    if (m_world)
    {
        const Aircraft& aircraft =
            m_world->GetPlayerAircraft();

        m_camera.SnapBehind(
            aircraft.GetPosition(),
            aircraft.GetFlightRotation()
        );
    }


    InputManager::Instance().SetMouseModeRelative();
}

// =========================
// Window Resize
// =========================

void GameScene::OnWindowSizeChanged(
    int width,
    int height
)
{
    if (width <= 0 || height <= 0)
    {
        return;
    }

    // 現在の画面サイズを保存
    m_screenWidth =
        static_cast<float>(width);

    m_screenHeight =
        static_cast<float>(height);

    // カメラのアスペクト比を更新
    m_camera.OnWindowSizeChanged(
        m_screenWidth,
        m_screenHeight
    );

    // HUDの画面サイズを更新
    if (m_gameHUD)
    {
        m_gameHUD->OnWindowSizeChanged(
            m_screenWidth,
            m_screenHeight
        );
    }

    // Terrain Motionの前フレーム情報をリセット
    m_hasPreviousTerrainCameraPosition = false;

    // HUDの画面座標を更新
    UpdateHUD();
}

void GameScene::Update(float dt)
{
    // BaseScene のリストに入っている他のオブジェクト等があれば更新
    BaseScene::Update(dt);

    // GameWorldの更新

    if (m_world)
    {
        // プレイヤーの入力から操作指示を生成
        AircraftCommand command =
            m_playerController.CreateCommandFromInput(dt);

        // GameWorldへ操作指示を渡す
        m_world->SetPlayerCommand(command);

        // Aircraftの移動・姿勢を更新
        m_world->Update(dt);
    }

    // =========================
    // CameraManager Update
    // =========================

    if (m_world)
    {
        const Aircraft& aircraft =
            m_world->GetPlayerAircraft();

        auto& input = InputManager::Instance();

        // =========================
        // Camera Mode Switch
        // =========================

        // Cキーを押した瞬間だけ切り替え
        if (input.IsKeyTriggered(
            DirectX::Keyboard::Keys::V
        ))
        {
            m_camera.ToggleMode();
            m_hasPreviousTerrainCameraPosition = false;
        }

        // =========================
        // Rear View
        // =========================

        const bool altPressed =
            input.IsKeyDown(
                DirectX::Keyboard::Keys::C
            );

        // 後方確認はTPSモードのみ
        const bool lookBack =
            altPressed && !m_camera.IsCockpitMode();

        if (lookBack != m_previousTerrainLookBack)
        {
            m_hasPreviousTerrainCameraPosition = false;
        }

        m_previousTerrainLookBack = lookBack;

        m_camera.SetLookBack(lookBack);

        // =========================
        // Camera Update
        // =========================

        m_camera.Update(
            dt,
            aircraft.GetPosition(),
            aircraft.GetFlightRotation(),
            aircraft.GetRotation(),
            aircraft.GetSpeed(),
            aircraft.GetBankAngle()
        );
    }


    if (UpdateGameState())
    {
        return;
    }

    if (m_world && m_aircraftEffectRenderer)
    {
        const Aircraft& aircraft =
            m_world->GetPlayerAircraft();

        m_aircraftEffectRenderer->Update(
            dt,
            aircraft
        );
    }

	UpdateHUD();
}

// =========================
// Render Camera
// =========================

bool GameScene::TryGetRenderCamera(
    Matrix& view,
    Matrix& projection,
    Vector3& position
) const
{
    view = m_camera.GetViewMatrix();

    projection = m_camera.GetProjMatrix();

    position = m_camera.GetPosition();

    return true;
}

void GameScene::Draw(
    ID3D11DeviceContext* context,
    ModelRenderer* modelRenderer,
    DirectX::CommonStates* states,
    const Matrix& /*view*/,
    const Matrix& /*proj*/
)
{
    const Matrix camView =
        m_camera.GetViewMatrix();

    const Matrix camProj =
        m_camera.GetProjMatrix();

    // =========================
    // Terrain Motion Vector
    // =========================

    const Vector3 currentCameraPosition =
        m_camera.GetPosition();

    const Matrix currentViewProjection =
        camView * camProj;

    // 初回描画・視点切り替え時
    if (!m_hasPreviousTerrainCameraPosition)
    {
        m_previousTerrainCameraPosition =
            currentCameraPosition;
    }

    // カメラの位置変化
    const Vector3 cameraMovement =
        currentCameraPosition -
        m_previousTerrainCameraPosition;

    // 前フレームの位置と現在の回転を使用
    const Matrix previousTranslationView =
        Matrix::CreateTranslation(cameraMovement)
        * camView;

    // FOVも現在のものを使用
    const Matrix previousTranslationViewProjection =
        previousTranslationView * camProj;

    // =========================
    // Directional Light
    // =========================

    const Vector3 lightDirection =
        AtmosphereLighting::GetLightDirection();

    //const Vector3 lightDirection(
    //    -0.7f,
    //    -3.0f,
    //    -0.4f
    //);

    if (modelRenderer)
    {
        modelRenderer->SetLight(
            lightDirection,
            FlightTuning::Lighting::ModelLightIntensity,
            AtmosphereLighting::GetSunLightColor(),
            FlightTuning::Lighting::ModelAmbientStrength
        );

        modelRenderer->SetCameraPosition(
            m_camera.GetPosition()
        );
    }

    // =========================
    // Shared CSM Shadow Pass
    // =========================

    const bool shadowReady = m_world && SceneShadowRender::Render(
        m_shadowMap.get(), context, modelRenderer, states,
        camView, camProj, lightDirection,
        [&](const CascadeLightMatrices& matrices, float cullingMargin)
        {            
            if (m_terrainModel)
            {
                SceneShadowRender::DrawTerrainDepth(
                    context, modelRenderer, *m_terrainModel,
                    m_world->GetTerrain(), m_terrainLocalBounds,
                    m_world->GetPlayerAircraft().GetPosition(),
                    0.0f, matrices, cullingMargin);
            }

            if (m_playerAircraftModel)
            {
                const Matrix correction =
                    AircraftRender::CreateModelCorrection(*m_playerAircraftModel);

                SceneShadowRender::DrawAircraftDepth(
                    context, modelRenderer, *m_playerAircraftModel,
                    correction, m_world->GetPlayerAircraft(), matrices);

                for (const auto& enemy : m_world->GetEnemyFighters())
                {
                    SceneShadowRender::DrawAircraftDepth(
                        context, modelRenderer, *m_playerAircraftModel,
                        correction, enemy.aircraft, matrices);
                }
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


    // =========================
    // Heightmap Terrain Draw
    // =========================

    if (m_world &&
        m_terrainModel &&
        context &&
        modelRenderer &&
        states)
    {
        // Terrain Motion Vector Debug
        modelRenderer->SetTerrainMotionDebug(
            currentViewProjection,
            previousTranslationViewProjection
        );

        TerrainRender::DrawTiles(
            context,
            modelRenderer,
            states,
            *m_terrainModel,
            m_world->GetTerrain(),
            m_world->GetTerrainSettings(),
            m_terrainRockTexture.Get(),
            m_terrainGroundTexture.Get(),
            m_world->GetPlayerAircraft().GetPosition(),
            camView,
            camProj
        );

        modelRenderer->DisableTerrainMotionDebug();
    }

    // 次のフレームのために現在の行列を保存
    m_previousTerrainCameraPosition =
        currentCameraPosition;

    m_hasPreviousTerrainCameraPosition = true;

    // =========================
    // Player Aircraft Draw
    // =========================

    if (m_world &&
        m_playerAircraftModel &&
        modelRenderer &&
        states &&
        !m_camera.IsCockpitMode())
    {
        const Aircraft& aircraft =
            m_world->GetPlayerAircraft();

        // モデル固有の向き・大きさを補正
        const Matrix playerModelCorrection =
            AircraftRender::CreateModelCorrection(*m_playerAircraftModel);

        // Aircraftの回転を描画へ反映


        const Matrix world =
            AircraftRender::CreateWorldMatrix(playerModelCorrection, aircraft);



        modelRenderer->Draw(
            context,
            *m_playerAircraftModel,
            world,
            camView,
            camProj,
            states->LinearWrap(),
            1.0f
        );
    }


    // FPS視点では自機スラスターを描画しない
    if (!m_camera.IsCockpitMode())
    {
        DrawThrusterEffects(
            context,
            states
        );
    }

    // =========================
    // Enemy Fighters Draw
    // =========================

    if (m_world &&
        m_playerAircraftModel &&
        context &&
        modelRenderer &&
        states)
    {
        const auto& enemies =
            m_world->GetEnemyFighters();

        // モデル補正は全敵機で共通
        const Matrix enemyModelCorrection =
            AircraftRender::CreateModelCorrection(*m_playerAircraftModel);

        for (const auto& enemy : enemies)
        {
            const Aircraft& aircraft =
                enemy.aircraft;

            // 撃墜された敵機は描画しない
            if (aircraft.IsDestroyed())
            {
                continue;
            }

            const Matrix world =
                AircraftRender::CreateWorldMatrix(enemyModelCorrection, aircraft);

            modelRenderer->Draw(
                context,
                *m_playerAircraftModel,
                world,
                camView,
                camProj,
                states->LinearWrap(),
                1.0f
            );
        }
    }



    // =========================
    // Player Bullet Draw
    // =========================

    if (m_world &&
        m_bulletModel &&
        context &&
        modelRenderer &&
        states)
    {
        const auto& bullets =
            m_world->GetProjectileSystem().GetBullets();

        const Matrix bulletModelCorrection =
            Matrix::CreateTranslation(
                -m_bulletModel->GetCenter()
            )
            * Matrix::CreateScale(
                m_bulletModel->GetRecommendedScale() * 0.1f
            );

        for (const auto& bullet : bullets)
        {
            Vector3 direction = bullet.velocity;

            if (direction.LengthSquared() < 0.0001f)
            {
                continue;
            }

            direction.Normalize();

            // 弾丸が向いている方向を計算
            Vector3 up = Vector3::Up;

            if (std::abs(direction.Dot(up)) > 0.99f)
            {
                up = Vector3::Right;
            }

            const Matrix rotation =
                Matrix::CreateWorld(
                    Vector3::Zero,
                    direction,
                    up
                );

            const Matrix world =
                bulletModelCorrection
                * rotation
                * Matrix::CreateTranslation(
                    bullet.position
                );

            modelRenderer->Draw(
                context,
                *m_bulletModel,
                world,
                camView,
                camProj,
                states->LinearWrap(),
                1.0f
            );
        }


        // =========================
        // Missile Draw (Temporary)
        // =========================

        if (m_world && m_bulletModel &&
            context && modelRenderer && states)
        {
            const auto& missiles =
                m_world->GetProjectileSystem().GetMissiles();

            for (const auto& missile : missiles)
            {
                Vector3 direction = missile.velocity;

                if (direction.LengthSquared() < 0.0001f)
                {
                    continue;
                }

                direction.Normalize();

                Vector3 up = Vector3::Up;

                if (std::abs(direction.Dot(up)) > 0.98f)
                {
                    up = Vector3::Right;
                }

                const Matrix missileModelCorrection =
                    Matrix::CreateTranslation(
                        -m_bulletModel->GetCenter()
                    )
                    * Matrix::CreateScale(
                        m_bulletModel->GetRecommendedScale()
                        * 0.3f
                    );

                const Matrix world =
                    missileModelCorrection
                    * Matrix::CreateWorld(
                        missile.position,
                        direction,
                        up
                    );

                modelRenderer->Draw(
                    context,
                    *m_bulletModel,
                    world,
                    camView,
                    camProj,
                    states->LinearWrap(),
                    1.0f
                );
            }
        }

    }


    // =========================
    // SAM Sites Draw (Temporary)
    // =========================

    if (m_world &&
        m_bulletModel &&
        context &&
        modelRenderer &&
        states)
    {
        const auto& sams =
            m_world->GetSAMSites();

        // 仮モデルの大きさ
        constexpr float samModelScale = 5.0f;

        const Matrix modelCorrection =
            Matrix::CreateTranslation(
                -m_bulletModel->GetCenter()
            )
            * Matrix::CreateScale(
                m_bulletModel->GetRecommendedScale()
                * samModelScale
            );

        for (const auto& sam : sams)
        {
            // 破壊済みのSAMは描画しない
            if (sam.IsDestroyed())
            {
                continue;
            }

            // SAMの設置位置
            const Vector3 position =
                sam.GetPosition();

            // ワールド行列
            const Matrix world =
                modelCorrection
                * Matrix::CreateTranslation(position);

            modelRenderer->Draw(
                context,
                *m_bulletModel,
                world,
                camView,
                camProj,
                states->LinearWrap(),
                1.0f
            );
        }
    }

    // =========================
    // Wingtip Vapor Draw
    // =========================

    if (m_world &&
        m_aircraftEffectRenderer &&
        context &&
        states &&
        !m_camera.IsCockpitMode() &&
        !m_world->GetPlayerAircraft().IsDestroyed())
    {
        m_aircraftEffectRenderer->DrawWingtipVapor(
            context,
            m_camera.GetPosition(),
            camView,
            camProj,
            states
        );
    }

    // Clear shadow resources before the next scene or post-process.
    SceneShadowRender::Clear(context, modelRenderer);
}


void GameScene::DrawSprite(
    DirectX::SpriteBatch* spriteBatch
)
{
    // 既存オブジェクトのSprite描画
    BaseScene::DrawSprite(spriteBatch);

    // HUDはGameSceneから直接描画
    if (m_gameHUD)
    {
        m_gameHUD->DrawSprite(spriteBatch);
    }
}


void GameScene::DrawHeatDistortion(
    ID3D11DeviceContext* context,
    ID3D11ShaderResourceView* sceneTexture,
    DirectX::CommonStates* states
)
{
    // FPS視点では自機の熱歪みを描画しない
    if (m_camera.IsCockpitMode())
    {
        return;
    }

    if (!m_world ||
        !m_aircraftEffectRenderer ||
        !context ||
        !sceneTexture ||
        !states)
    {
        return;
    }

    const Aircraft& aircraft =
        m_world->GetPlayerAircraft();

    m_aircraftEffectRenderer->DrawHeatDistortion(
        context,
        sceneTexture,
        aircraft,
        m_camera.GetPosition(),
        m_camera.GetViewMatrix(),
        m_camera.GetProjMatrix(),
        states
    );
}


float GameScene::GetSpeedBlurStrength() const
{
    if (!m_world)
    {
        return 0.0f;
    }

    const Aircraft& aircraft =
        m_world->GetPlayerAircraft();

    if (aircraft.IsDestroyed())
    {
        return 0.0f;
    }

    const float speed = aircraft.GetSpeed();

    const float ratio = std::clamp(
        (speed - FlightTuning::MotionBlur::Radial::StartSpeed)
        / (FlightTuning::MotionBlur::Radial::MaxSpeed
            - FlightTuning::MotionBlur::Radial::StartSpeed),
        0.0f,
        1.0f
    );

    // 速度に応じて徐々に強くする
    return ratio * ratio
        * FlightTuning::MotionBlur::Radial::Strength;
}

bool GameScene::UpdateGameState()
{
    if (!m_world)
    {
        return false;
    }

    // =========================
    // Debug Mission Result
    // =========================

    if (DebugSettings::EnableDebugKeys &&
        m_world->GetMissionState() ==
        GameWorld::MissionState::Playing)
    {
        auto& input = InputManager::Instance();

        // U : Force Clear
        if (input.IsKeyTriggered(Keyboard::Keys::U))
        {
            m_world->DebugForceMissionResult(
                GameWorld::MissionState::Clear
            );

            OutputDebugStringA(
                "[Debug] Force Mission Clear\n"
            );
        }

        // I : Force Failed
        else if (input.IsKeyTriggered(Keyboard::Keys::I))
        {
            m_world->DebugForceMissionResult(
                GameWorld::MissionState::Failed
            );

            OutputDebugStringA(
                "[Debug] Force Mission Failed\n"
            );
        }
    }

    // =========================
    // Mission Evaluation
    // =========================

    m_world->EvaluateMission();

    const auto state =
        m_world->GetMissionState();

    if (state == GameWorld::MissionState::Playing)
    {
        return false;
    }

    // =========================
    // Result Transition
    // =========================

    const auto result =
        state == GameWorld::MissionState::Clear
        ? SceneManager::ResultType::Clear
        : SceneManager::ResultType::Failed;

    SceneManager::Instance().SetResultType(result);

    SceneManager::Instance().ChangeScene(
        SceneManager::SceneType::Result
    );

    return true;
}

void GameScene::UpdateHUD()
{
    if (!m_gameHUD || !m_world)
    {
        return;
    }


    const Aircraft& aircraft =
        m_world->GetPlayerAircraft();


    // =========================
    // Mouse Aim Marker
    // =========================

    Vector2 mouseAim =
        m_playerController.GetAimOffset();

    const float screenWidth = m_screenWidth;
    const float screenHeight = m_screenHeight;

    float screenCenterX =
        screenWidth * 0.5f;

    float screenCenterY =
        screenHeight * 0.5f;

    Vector2 mouseAimScreenPos(
        screenCenterX
        + mouseAim.x * screenCenterX,

        screenCenterY
        - mouseAim.y * screenCenterY
    );

    m_gameHUD->SetCrosshairPosition(
        mouseAimScreenPos
    );

    // =========================
    // Aircraft Forward Marker
    // =========================


    Vector3 aircraftForward =
        Vector3::Transform(
            Vector3::Backward,
            aircraft.GetRotation()
        );

    aircraftForward.Normalize();

    Vector3 forwardWorldPos =
        aircraft.GetPosition()
        + aircraftForward * 100.0f;

    DirectX::SimpleMath::Viewport forwardMarkerViewport(
        0.0f,
        0.0f,
        screenWidth,
        screenHeight
    );

    Vector3 forwardScreenPos =
        forwardMarkerViewport.Project(
            forwardWorldPos,
            m_camera.GetProjMatrix(),
            m_camera.GetViewMatrix(),
            Matrix::Identity
        );

    const float uiScale = std::min(
        screenWidth / FlightTuning::Screen::Width,
        screenHeight / FlightTuning::Screen::Height
    );

    const float forwardReticleYOffset =
        30.0f * uiScale;

    m_gameHUD->SetReticlePosition(
        Vector2(
            forwardScreenPos.x,
            forwardScreenPos.y + forwardReticleYOffset
        )
    );

    // =========================
    // HUD Display Speed
    // =========================
    
    m_gameHUD->SetSpeed(
        aircraft.GetSpeed()
    );

    // =========================
    // Radar
    // =========================

    std::vector<RadarEnemyInfo> radarEnemies;

    const Vector3 playerPos =
        aircraft.GetPosition();

    // プレイヤーの右方向
    Vector3 playerRight =
        Vector3::Transform(
            Vector3::Right,
            aircraft.GetFlightRotation()
        );

    // レーダーでは水平面上の方向を使用
    playerRight.y = 0.0f;

    if (playerRight.LengthSquared() > 0.0001f)
    {
        playerRight.Normalize();
    }
    else
    {
        playerRight = Vector3::Right;
    }

    // プレイヤーの水平方向の前方
    Vector3 playerForward =
        playerRight.Cross(Vector3::Up);

    playerForward.Normalize();

    // 新しい敵戦闘機を取得
    const auto& enemies =
        m_world->GetEnemyFighters();

    for (const auto& enemy : enemies)
    {
        const Aircraft& enemyAircraft =
            enemy.aircraft;

        // 撃墜済みの敵機は表示しない
        if (enemyAircraft.IsDestroyed())
        {
            continue;
        }

        Vector3 toEnemy =
            enemyAircraft.GetPosition()
            - playerPos;

        // 高度差
        const float heightDiff = toEnemy.y;

        // 水平方向の距離を計算
        toEnemy.y = 0.0f;

        const float localX =
            toEnemy.Dot(playerRight);

        const float localZ =
            toEnemy.Dot(playerForward);

        Vector2 radarPos(
            localX,
            -localZ
        );

        radarPos *=
            FlightTuning::HUD::RadarScale;

        RadarEnemyInfo info{};

        info.position = radarPos;
        info.heightDiff = heightDiff;

        radarEnemies.push_back(info);
    }

    // 生存中の敵機だけをHUDに渡す
    m_gameHUD->SetRadarEnemies(radarEnemies);


    // =========================
    // Lock State
    // =========================

    m_gameHUD->SetLockComplete(
        m_world->IsPlayerLockOnComplete()
    );

    m_gameHUD->ClearLockTarget();

    const int targetIndex =
        m_world->GetPlayerLockOnTargetIndex();

    const auto& sams =
        m_world->GetSAMSites();

    bool hasTarget = false;
    Vector3 targetPosition = Vector3::Zero;

    if (targetIndex >= 0)
    {
        const std::size_t id =
            static_cast<std::size_t>(targetIndex);

        // =========================
        // Enemy Fighter
        // =========================

        if (id < enemies.size())
        {
            const Aircraft& targetAircraft =
                enemies[id].aircraft;

            if (!targetAircraft.IsDestroyed())
            {
                targetPosition =
                    targetAircraft.GetPosition();

                hasTarget = true;
            }
        }
        // =========================
        // SAM Site
        // =========================
        else
        {
            const std::size_t samIndex =
                id - enemies.size();

            if (samIndex < sams.size())
            {
                const SAMSite& sam =
                    sams[samIndex];

                if (!sam.IsDestroyed())
                {
                    targetPosition =
                        sam.GetPosition()
                        + Vector3::Up * 3.0f;

                    hasTarget = true;
                }
            }
        }
    }

    // =========================
    // Draw Lock Marker
    // =========================

    if (hasTarget)
    {
        DirectX::SimpleMath::Viewport lockMarkerViewport(
            0.0f,
            0.0f,
            screenWidth,
            screenHeight
        );

        const Vector3 screenPos =
            lockMarkerViewport.Project(
                targetPosition,
                m_camera.GetProjMatrix(),
                m_camera.GetViewMatrix(),
                Matrix::Identity
            );

        if (screenPos.z >= 0.0f &&
            screenPos.z <= 1.0f)
        {
            m_gameHUD->SetLockTargetPosition(
                Vector2(
                    screenPos.x,
                    screenPos.y
                )
            );
        }
    }


}

void GameScene::DrawThrusterEffects(
    ID3D11DeviceContext* context,
    DirectX::CommonStates* states
)
{
    if (!m_world ||
        !m_aircraftEffectRenderer ||
        !context ||
        !states)
    {
        return;
    }

    const Aircraft& aircraft =
        m_world->GetPlayerAircraft();

    const Matrix camView =
        m_camera.GetViewMatrix();

    const Matrix camProj =
        m_camera.GetProjMatrix();

    const Vector3 cameraPosition =
        m_camera.GetPosition();

    // スラスターグロー
    m_aircraftEffectRenderer->DrawGlow(
        context,
        aircraft,
        cameraPosition,
        camView,
        camProj,
        states
    );
}
