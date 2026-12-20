
#pragma once

#include <SimpleMath.h>

// =========================
// Common Camera State
// =========================

struct CameraState
{
    using Vector3 =
        DirectX::SimpleMath::Vector3;

    using Matrix =
        DirectX::SimpleMath::Matrix;

    // Camera Position
    Vector3 position = Vector3::Zero;

    // Look At Target
    Vector3 lookTarget = Vector3::Backward;

    // Camera Up Direction
    Vector3 up = Vector3::Up;

    // Matrices
    Matrix view = Matrix::Identity;
    Matrix projection = Matrix::Identity;

    // Vertical Field of View (Degrees)
    float fovDegrees = 45.0f;
};
