
#include "pch.h"
#include "Aircraft.h"
#include <algorithm>

#include "../../Config/FlightTuning.h"

void Aircraft::Update(
    float dt,
    const AircraftCommand& command
)
{
    using namespace DirectX::SimpleMath;

    //  飛行パラメータ

    const float minSpeed =
        FlightTuning::Aircraft::MinSpeed;

    const float maxSpeed =
        FlightTuning::Aircraft::MaxSpeed;

    const float acceleration =
        FlightTuning::Aircraft::Acceleration;

    const float deceleration =
        FlightTuning::Aircraft::Deceleration;

    // =========================
    // Speed
    // =========================

    float throttle = std::clamp(
        command.throttle,
        -1.0f,
        1.0f
    );

    if (throttle > 0.0f)
    {
        m_speed +=
            throttle * acceleration * dt;
    }
    else if (throttle < 0.0f)
    {
        m_speed +=
            throttle * deceleration * dt;
    }

    m_speed = std::clamp(
        m_speed,
        minSpeed,
        maxSpeed
    );

    // =========================
    // Rotation
    // =========================

    constexpr float yawSpeed =
        DirectX::XMConvertToRadians(30.0f);

    constexpr float pitchSpeed =
        DirectX::XMConvertToRadians(30.0f);

    // 操作入力を -1.0 ～ 1.0 に制限
    float steerX = std::clamp(
        command.steerX,
        -1.0f,
        1.0f
    );

    float steerY = std::clamp(
        command.steerY,
        -1.0f,
        1.0f
    );

    const float controlMinSpeed = minSpeed;
    const float controlMaxSpeed = maxSpeed;

    // 速度を0～1へ正規化
    float speedRatio = std::clamp(
        (m_speed - controlMinSpeed)
        / (controlMaxSpeed - controlMinSpeed),
        0.0f,
        1.0f
    );

    // 速度による旋回性能
    float turnAuthority = 1.0f;

    if (speedRatio < 0.5f)
    {
        // 低速では操舵が弱く、中速へ向けて強くなる
        turnAuthority =
            0.55f + 0.45f * (speedRatio / 0.5f);
    }
    else
    {
        // 高速域では少し旋回しにくくなる
        turnAuthority =
            1.0f - 0.25f * ((speedRatio - 0.5f) / 0.5f);
    }

    // =========================
    // Low Speed Performance
    // =========================

    const float lowSpeedThreshold =
        FlightTuning::Aircraft::LowSpeedThreshold;

    // 0 = 通常、1 = 低速による性能低下が最大
    m_lowSpeedFactor = std::clamp(
        (lowSpeedThreshold - m_speed)
        / (lowSpeedThreshold - minSpeed),
        0.0f,
        1.0f
    );

    // 低速では操縦性能を最大50%低下させる
    turnAuthority *=
        1.0f - 0.5f * m_lowSpeedFactor;

    // 1フレームあたりの回転量

    float yawDelta =
        steerX * yawSpeed * turnAuthority * dt;

    float pitchDelta =
        -steerY * pitchSpeed * turnAuthority * dt;



    // =========================
    // Bank Control
    // =========================

    // 中速域まで最大バンク角が増加
    float bankSpeedFactor = std::clamp(
        speedRatio / 0.7f,
        0.0f,
        1.0f
    );

    float maxBankDegrees =
        35.0f + 35.0f * bankSpeedFactor;

    const float maxBankAngle =
        DirectX::XMConvertToRadians(maxBankDegrees);


    // バンク角の追従速度
    constexpr float bankResponse = 3.0f;

    // 右旋回で右に傾く
    float targetBank =
        -steerX * maxBankAngle;

    // 現在のバンク角を目標角へ補間
    float b = std::clamp(
        bankResponse * dt,
        0.0f,
        1.0f
    );

    float nextBank =
        m_bankAngle +
        (targetBank - m_bankAngle) * b;

    // 今フレームのロール回転量
    //float rollDelta = nextBank - m_bankAngle;

    m_bankAngle = nextBank;

    // =========================
    // Apply Rotation
    // =========================

    m_bankAngle = nextBank;

    // ピッチ：機体のローカルX軸を基準に回転
    Matrix pitchRotation =
        Matrix::CreateRotationX(pitchDelta);

    // ヨー：ワールドのY軸を基準に回転
    Matrix yawRotation =
        Matrix::CreateRotationY(yawDelta);

    // ピッチとヨーを別々の基準軸で適用
    Matrix flightMatrix =
        pitchRotation
        * Matrix::CreateFromQuaternion(m_flightRotation)
        * yawRotation;

    m_flightRotation =
        Quaternion::CreateFromRotationMatrix(flightMatrix);

    m_flightRotation.Normalize();

    // ② 現在のバンク角を機体の向きに適用
    Matrix bankMatrix =
        Matrix::CreateRotationZ(m_bankAngle);

    Matrix finalRotation =
        bankMatrix * Matrix::CreateFromQuaternion(m_flightRotation);

    // ③ 最終的な機体姿勢
    m_rotation =
        Quaternion::CreateFromRotationMatrix(finalRotation);

    m_rotation.Normalize();


    // =========================
    // Forward
    // =========================

    Vector3 forward =
        Vector3::Transform(
            Vector3::Backward,
            m_rotation
        );

    forward.Normalize();


    // =========================
    // Turn Drag
    // =========================

    // 操舵の強さ（0～1）
    float turnInput = std::clamp(
        std::sqrt(
            steerX * steerX +
            steerY * steerY
        ),
        0.0f,
        1.0f
    );

    // 高速ほど旋回抵抗が大きくなる
    float turnDragSpeedRatio = std::clamp(
        (m_speed - minSpeed) /
        (maxSpeed - minSpeed),
        0.0f,
        1.0f
    );

    // 旋回抵抗の強さ（仮設定）
    constexpr float turnDragStrength = 10.0f;

    // 急旋回ほど抵抗が強くなる
    float turnDrag =
        turnDragStrength
        * turnInput * turnInput
        * (0.5f + 0.5f * turnDragSpeedRatio);

    // 旋回抵抗によって速度を減らす
    m_speed = std::max(
        minSpeed,
        m_speed - turnDrag * dt
    );

    Vector3 targetVelocity = forward * m_speed;

    // 移動方向が機首の向きに追従する速さ
    constexpr float velocityResponse = 3.0f;

    float v = std::clamp(
        velocityResponse * dt,
        0.0f,
        1.0f
    );

    // 更新前の速度を保存
    Vector3 previousVelocity = m_velocity;

    // 現在の速度から目標速度へ滑らかに変化
    m_velocity = Vector3::Lerp(
        m_velocity,
        targetVelocity,
        v
    );

    // =========================
    // Low Speed Sink
    // =========================

    // 低速時に発生する下向きの加速度
    //constexpr float lowSpeedSinkAcceleration = 12.0f;

    //m_velocity.y -=
    //    lowSpeedSinkAcceleration
    //    * m_lowSpeedFactor
    //    * dt;


    // =========================
    // G Load
    // =========================

    m_gLoad = 1.0f;

    if (dt > 0.0001f &&
        previousVelocity.LengthSquared() > 0.0001f &&
        m_velocity.LengthSquared() > 0.0001f)
    {
        // 更新前後の移動方向
        Vector3 previousDirection = previousVelocity;
        Vector3 currentDirection = m_velocity;

        previousDirection.Normalize();
        currentDirection.Normalize();

        // 移動方向の変化量
        float directionChange =
            (currentDirection - previousDirection).Length();

        // 旋回による加速度の概算
        float turnAcceleration =
            m_velocity.Length() * directionChange / dt;

        // 1ゲーム単位 ≒ 1m と仮定した参考値
        constexpr float gravity = 9.81f;

        float turnG = turnAcceleration / gravity;

        // 水平飛行の1Gを基準に負荷を計算
        m_gLoad = std::sqrt(
            1.0f + turnG * turnG
        );
    }

    m_position += m_velocity * dt;
}

void Aircraft::Initialize(
    const DirectX::SimpleMath::Vector3& position,
    const DirectX::SimpleMath::Quaternion& rotation,
    float speed,
    int hp
)
{
    m_position = position;

    m_rotation = rotation;
    m_rotation.Normalize();
    m_flightRotation = m_rotation;

    m_speed = speed;
    m_hp = hp;

    m_lowSpeedFactor = 0.0f;
    m_gLoad = 1.0f;

    // 初期の進行方向は機体の前方向
    // このプロジェクトではローカル+Zが前
    auto forward =
        DirectX::SimpleMath::Vector3::Transform(
            DirectX::SimpleMath::Vector3::Backward,
            m_rotation
        );

    forward.Normalize();

    m_velocity = forward * m_speed;
}

