
#pragma once

#include <SimpleMath.h>

class CollisionSystem
{
public:
    CollisionSystem() = default;
    ~CollisionSystem() = default;

    // ü•ª‚Æ‹…‚Ì“–‚½‚è”»’è
    static bool IntersectsSegmentSphere(
        const DirectX::SimpleMath::Vector3& start,
        const DirectX::SimpleMath::Vector3& end,
        const DirectX::SimpleMath::Vector3& center,
        float radius
    );
};
