
#include "pch.h"
#include "CollisionSystem.h"

#include <algorithm>

using namespace DirectX::SimpleMath;

bool CollisionSystem::IntersectsSegmentSphere(
    const Vector3& start,
    const Vector3& end,
    const Vector3& center,
    float radius
)
{
    if (radius <= 0.0f)
    {
        return false;
    }

    // 弾丸の移動ベクトル
    const Vector3 segment = end - start;

    const float lengthSq =
        segment.LengthSquared();

    // 弾丸がほとんど移動していない場合
    if (lengthSq < 0.000001f)
    {
        return (start - center).LengthSquared()
            <= radius * radius;
    }

    // =========================
    // Closest Point on Segment
    // =========================

    // 球の中心が線分上のどこに近いか
    float t =
        (center - start).Dot(segment)
        / lengthSq;

    // 線分の範囲（0～1）に制限
    t = std::clamp(
        t,
        0.0f,
        1.0f
    );

    // 線分上の最近接点
    const Vector3 closestPoint =
        start + segment * t;

    // =========================
    // Collision Check
    // =========================

    const float distanceSq =
        (closestPoint - center).LengthSquared();

    return distanceSq <= radius * radius;
}
