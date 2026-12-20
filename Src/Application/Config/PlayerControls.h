#pragma once

#include <Keyboard.h>

namespace PlayerControls
{
    // =========================
    // Speed
    // =========================

    inline constexpr DirectX::Keyboard::Keys Accelerate =
        DirectX::Keyboard::Keys::W;

    inline constexpr DirectX::Keyboard::Keys Decelerate =
        DirectX::Keyboard::Keys::S;


    // =========================
    // Pitch
    // =========================

    inline constexpr DirectX::Keyboard::Keys PitchUp =
        DirectX::Keyboard::Keys::Up;

    inline constexpr DirectX::Keyboard::Keys PitchDown =
        DirectX::Keyboard::Keys::Down;


    // =========================
    // Roll
    // =========================

    inline constexpr DirectX::Keyboard::Keys RollLeft =
        DirectX::Keyboard::Keys::Left;

    inline constexpr DirectX::Keyboard::Keys RollRight =
        DirectX::Keyboard::Keys::Right;


    // =========================
    // Yaw
    // =========================

    inline constexpr DirectX::Keyboard::Keys YawLeft =
        DirectX::Keyboard::Keys::A;

    inline constexpr DirectX::Keyboard::Keys YawRight =
        DirectX::Keyboard::Keys::D;


    // =========================
    // Weapon
    // =========================

    inline constexpr DirectX::Keyboard::Keys Gun =
        DirectX::Keyboard::Keys::Space;

    inline constexpr DirectX::Keyboard::Keys Missile =
        DirectX::Keyboard::Keys::LeftShift;
}