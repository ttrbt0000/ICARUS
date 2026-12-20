#include "pch.h"
#include "WingtipVaporEffect.h"

#include "../../Config/FlightTuning.h"

#include <algorithm>
#include <vector>

bool WingtipVaporEffect::Initialize(
    ID3D11Device* device
)
{
    using namespace DirectX;

    if (!device)
    {
        return false;
    }

    // =========================
    // Device Context
    // =========================

    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;

    device->GetImmediateContext(
        context.GetAddressOf()
    );

    if (!context)
    {
        return false;
    }

    // =========================
    // Basic Effect
    // =========================

    m_effect =
        std::make_unique<BasicEffect>(device);

    m_effect->SetVertexColorEnabled(true);
    m_effect->SetLightingEnabled(false);
    m_effect->SetTextureEnabled(false);

    // =========================
    // Input Layout
    // =========================

    const void* shaderByteCode = nullptr;
    size_t shaderByteCodeLength = 0;

    m_effect->GetVertexShaderBytecode(
        &shaderByteCode,
        &shaderByteCodeLength
    );

    HRESULT hr = device->CreateInputLayout(
        VertexPositionColor::InputElements,
        static_cast<UINT>(
            VertexPositionColor::InputElementCount
            ),
        shaderByteCode,
        shaderByteCodeLength,
        m_inputLayout.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // =========================
    // Primitive Batch
    // =========================

    m_batch = std::make_unique<
        PrimitiveBatch<VertexPositionColor>
    >(context.Get());

    Reset();

    return true;
}

void WingtipVaporEffect::Update(
    float dt,
    const DirectX::SimpleMath::Vector3& position,
    float strength
)
{
    using namespace DirectX::SimpleMath;

    if (dt <= 0.0f)
    {
        return;
    }

    constexpr float lifetime =
        FlightTuning::WingtipVapor::Lifetime;

    constexpr float sampleInterval =
        FlightTuning::WingtipVapor::SampleInterval;

    strength = std::clamp(
        strength,
        0.0f,
        1.0f
    );

    // =========================
    // Initial Position
    // =========================

    if (!m_hasPreviousPosition || dt >= lifetime)
    {
        Reset();

        m_previousPosition = position;
        m_previousStrength = strength;

        m_hasPreviousPosition = true;

        m_points.push_back(
            { position, 0.0f, strength }
        );

        return;
    }

    // =========================
    // Update Lifetime
    // =========================

    for (auto& point : m_points)
    {
        point.age += dt;
    }

    while (!m_points.empty() &&
        m_points.front().age >= lifetime)
    {
        m_points.pop_front();
    }

    // =========================
    // Trail Sampling
    // =========================

    m_sampleTimer += dt;

    while (m_sampleTimer >= sampleInterval)
    {
        m_sampleTimer -= sampleInterval;

        const float age = m_sampleTimer;

        const float t = std::clamp(
            1.0f - age / dt,
            0.0f,
            1.0f
        );

        const Vector3 samplePosition =
            Vector3::Lerp(
                m_previousPosition,
                position,
                t
            );

        // 発生強度も座標と同様に補間する
        const float sampleStrength =
            m_previousStrength
            + (strength - m_previousStrength) * t;

        m_points.push_back(
            {
                samplePosition,
                age,
                sampleStrength
            }
        );
    }

    // =========================
    // Save Previous State
    // =========================

    m_previousPosition = position;
    m_previousStrength = strength;
}

void WingtipVaporEffect::Draw(
    ID3D11DeviceContext* context,
    const DirectX::SimpleMath::Vector3& cameraPosition,
    const DirectX::SimpleMath::Matrix& view,
    const DirectX::SimpleMath::Matrix& projection
)
{
    using namespace DirectX;
    using namespace DirectX::SimpleMath;

    if (!context ||
        !m_effect ||
        !m_batch ||
        !m_inputLayout ||
        m_points.empty())
    {
        return;
    }

    // =========================
    // Trail Parameters
    // =========================

    constexpr float lifetime =
        FlightTuning::WingtipVapor::Lifetime;

    constexpr float startWidth =
        FlightTuning::WingtipVapor::StartWidth;

    constexpr float endWidth =
        FlightTuning::WingtipVapor::EndWidth;

    constexpr float maxAlpha =
        FlightTuning::WingtipVapor::MaxAlpha;

    // =========================
    // Draw Points
    // =========================

    std::vector<TrailPoint> points(
        m_points.begin(),
        m_points.end()
    );

    // 最新の翼端座標までトレイルを接続
    if ((m_previousPosition -
        points.back().position).LengthSquared()
        > 0.000001f)
    {
        points.push_back(
            {
                m_previousPosition,
                0.0f,
                m_previousStrength
            }
        );
    }

    if (points.size() < 2)
    {
        return;
    }

    // =========================
    // Shader
    // =========================

    m_effect->SetWorld(Matrix::Identity);
    m_effect->SetView(view);
    m_effect->SetProjection(projection);

    m_effect->Apply(context);

    context->IASetInputLayout(
        m_inputLayout.Get()
    );

    // =========================
    // Ribbon Vertices
    // =========================

    struct RibbonRow
    {
        VertexPositionColor left;
        VertexPositionColor center;
        VertexPositionColor right;
    };

    RibbonRow previousRow{};

    Vector3 previousSide = Vector3::Zero;

    bool hasPreviousRow = false;

    m_batch->Begin();

    for (size_t i = 0; i < points.size(); ++i)
    {
        const TrailPoint& point = points[i];

        // -------------------------
        // Trail Direction
        // -------------------------

        const size_t previousIndex =
            (i > 0) ? i - 1 : i;

        const size_t nextIndex =
            (i + 1 < points.size()) ? i + 1 : i;

        Vector3 tangent =
            points[nextIndex].position
            - points[previousIndex].position;

        if (tangent.LengthSquared() < 0.000001f)
        {
            continue;
        }

        tangent.Normalize();

        // -------------------------
        // Camera Direction
        // -------------------------

        Vector3 toCamera =
            cameraPosition - point.position;

        if (toCamera.LengthSquared() > 0.000001f)
        {
            toCamera.Normalize();
        }

        // -------------------------
        // Ribbon Side Direction
        // -------------------------

        Vector3 side =
            tangent.Cross(toCamera);

        // カメラとトレイルの方向が
        // ほぼ平行な場合の対策
        if (side.LengthSquared() < 0.000001f)
        {
            side = tangent.Cross(Vector3::Up);

            if (side.LengthSquared() < 0.000001f)
            {
                side =
                    tangent.Cross(Vector3::Right);
            }
        }

        side.Normalize();

        // リボンの左右が突然反転するのを防ぐ
        if (hasPreviousRow &&
            side.Dot(previousSide) < 0.0f)
        {
            side = -side;
        }

        // -------------------------
        // Lifetime Ratio
        // -------------------------

        const float ageRatio = std::clamp(
            point.age / lifetime,
            0.0f,
            1.0f
        );

        const float remaining =
            1.0f - ageRatio;

        // Smoothstep Fade
        const float fade =
            remaining * remaining
            * (3.0f - 2.0f * remaining);

        // -------------------------
        // Width
        // -------------------------

        const float width =
            startWidth
            + (endWidth - startWidth)
            * ageRatio;

        const Vector3 offset =
            side * width * 0.5f;

        // -------------------------
        // Alpha
        // -------------------------

        const float alpha =
            maxAlpha
            * point.strength
            * fade;

        const Vector4 edgeColor(
            1.0f, 1.0f, 1.0f, 0.0f
        );

        const Vector4 centerColor(
            1.0f, 1.0f, 1.0f, alpha
        );

        // -------------------------
        // Create Ribbon Row
        // -------------------------

        RibbonRow row{};

        row.left = VertexPositionColor(
            point.position - offset,
            edgeColor
        );

        row.center = VertexPositionColor(
            point.position,
            centerColor
        );

        row.right = VertexPositionColor(
            point.position + offset,
            edgeColor
        );

        // -------------------------
        // Connect Ribbon Rows
        // -------------------------

        if (hasPreviousRow)
        {
            // 左半分
            m_batch->DrawQuad(
                previousRow.left,
                previousRow.center,
                row.center,
                row.left
            );

            // 右半分
            m_batch->DrawQuad(
                previousRow.center,
                previousRow.right,
                row.right,
                row.center
            );
        }

        previousRow = row;
        previousSide = side;

        hasPreviousRow = true;
    }

    m_batch->End();
}

void WingtipVaporEffect::Reset()
{
    m_points.clear();

    m_previousPosition =
        DirectX::SimpleMath::Vector3::Zero;

    m_hasPreviousPosition = false;

    m_sampleTimer = 0.0f;

    m_previousStrength = 0.0f;
}

bool WingtipVaporEffect::HasVisibleTrail() const
{
    if (m_points.empty())
    {
        return false;
    }

    // 最新の翼端の発生強度
    if (m_previousStrength > 0.0f)
    {
        return true;
    }

    // 過去に生成されたベイパーの確認
    return std::any_of(
        m_points.begin(),
        m_points.end(),
        [](const TrailPoint& point)
        {
            return point.strength > 0.0f;
        }
    );
}