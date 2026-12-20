#include "pch.h"
#include "DebugController.h"
#include "DebugSettings.h"

#include "../../Framework/Input/InputManager.h"

using namespace DirectX;

void DebugController::Update()
{
    if (!DebugSettings::EnableDebugKeys)
    {
        return;
    }

    auto& input = InputManager::Instance();

    // =========================
    // P : Terrain Motion Blur
    // =========================

    if (input.IsKeyTriggered(Keyboard::Keys::P))
    {
        auto& enabled =
            DebugSettings::Graphics::TerrainMotionBlur;

        enabled = !enabled;

        OutputDebugStringA(
            enabled
            ? "[Debug] Terrain Motion Blur: ON\n"
            : "[Debug] Terrain Motion Blur: OFF\n"
        );
    }

    // =========================
    // L : Radial Blur
    // =========================

    if (input.IsKeyTriggered(Keyboard::Keys::L))
    {
        auto& enabled =
            DebugSettings::Graphics::RadialBlur;

        enabled = !enabled;

        OutputDebugStringA(
            enabled
            ? "[Debug] Radial Blur: ON\n"
            : "[Debug] Radial Blur: OFF\n"
        );
    }

    // =========================
    // R : Reset Debug Settings
    // =========================

    if (input.IsKeyTriggered(Keyboard::Keys::R))
    {
        DebugSettings::Reset();

        OutputDebugStringA(
            "[Debug] Settings Reset\n"
        );
    }

    // =========================
    // M : Time of Day
    // =========================

    if (input.IsKeyTriggered(Keyboard::Keys::M))
    {
        DebugSettings::Graphics::SetSunset(
            !DebugSettings::Graphics::Sunset
        );

        OutputDebugStringA(
            DebugSettings::Graphics::Sunset
            ? "[Debug] Time of Day: SUNSET\n"
            : "[Debug] Time of Day: DAYTIME\n"
        );
    }

    // =========================
    // J : Aerial Perspective
    // =========================

    if (input.IsKeyTriggered(Keyboard::Keys::J))
    {
        auto& enabled =
            DebugSettings::Graphics::AerialPerspective;

        enabled = !enabled;

        OutputDebugStringA(
            enabled
            ? "[Debug] Aerial Perspective: ON\n"
            : "[Debug] Aerial Perspective: OFF\n"
        );
    }

    // =========================
    // K : Atmosphere Sky
    // =========================

    if (input.IsKeyTriggered(Keyboard::Keys::K))
    {
        auto& enabled =
            DebugSettings::Graphics::AtmosphereSky;

        enabled = !enabled;

        OutputDebugStringA(
            enabled
            ? "[Debug] Atmosphere Sky: ON\n"
            : "[Debug] Atmosphere Sky: OFF\n"
        );
    }

    // =========================
    // H : Shadow Map
    // =========================

    if (input.IsKeyTriggered(Keyboard::Keys::H))
    {
        auto& enabled =
            DebugSettings::Graphics::ShadowMap;

        enabled = !enabled;

        OutputDebugStringA(
            enabled
            ? "[Debug] Shadow Map: ON\n"
            : "[Debug] Shadow Map: OFF\n"
        );
    }

    // =========================
    // G : Shadow Debug Mode
    // =========================

    if (input.IsKeyTriggered(Keyboard::Keys::G))
    {
        auto& mode =
            DebugSettings::Graphics::ShadowDebugMode;

        mode = (mode + 1) % 3;

        switch (mode)
        {
        case 0:
            OutputDebugStringA(
                "[Debug] Shadow Mode: Normal\n"
            );
            break;

        case 1:
            OutputDebugStringA(
                "[Debug] Shadow Mode: Cascade Colors\n"
            );
            break;

        case 2:
            OutputDebugStringA(
                "[Debug] Shadow Mode: Shadow Factor\n"
            );
            break;
        }
    }

    // =========================
    // B : Wingtip Vapor
    // =========================

    if (input.IsKeyTriggered(Keyboard::Keys::B))
    {
        auto& enabled =
            DebugSettings::Graphics::WingtipVapor;

        enabled = !enabled;

        OutputDebugStringA(
            enabled
            ? "[Debug] Wingtip Vapor: ON\n"
            : "[Debug] Wingtip Vapor: OFF\n"
        );
    }
}