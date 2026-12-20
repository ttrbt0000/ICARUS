
#pragma once

namespace FlightTuning
{
    namespace Screen
    {
        inline constexpr float Width = 1280.0f;
        inline constexpr float Height = 720.0f;
    }

    namespace Atmosphere
    {
        inline constexpr bool Enabled = true;

        // =========================
        // GPU Profiling
        // =========================

        inline constexpr bool EnableGPUProfiling = true;
        inline constexpr int GPUProfilingSampleCount = 120;

        // ==========================
        // Transmittance LUT
        // ==========================

        inline constexpr bool EnableTransmittanceLUT = true;

        inline constexpr unsigned int TransmittanceLUTWidth = 256;
        inline constexpr unsigned int TransmittanceLUTHeight = 64;

        inline constexpr int TransmittanceLUTSampleCount = 256;

        // ==========================
        // Sky View LUT
        // ==========================

        inline constexpr bool EnableSkyViewLUT = true;

        inline constexpr unsigned int SkyViewLUTWidth = 192;
        inline constexpr unsigned int SkyViewLUTHeight = 108;

        inline constexpr int SkyViewLUTSampleCount = 32;

        // ==========================
        // Multi Scattering LUT
        // ==========================

        inline constexpr bool EnableMultiScatteringLUT = true;

        inline constexpr unsigned int MultiScatteringLUTWidth = 32;
        inline constexpr unsigned int MultiScatteringLUTHeight = 32;

        // Number of directions sampled over the sphere.
        inline constexpr int MultiScatteringDirectionCount = 64;

        // Number of ray marching samples per direction.
        inline constexpr int MultiScatteringSampleCount = 20;

        // Multiple scattering intensity multiplier.
        inline constexpr float MultiScatteringStrength = 1.0f;

        // ==========================
        // Aerial Perspective LUT
        // ==========================

        inline constexpr bool EnableAerialPerspectiveLUT = true;

        inline constexpr unsigned int AerialPerspectiveLUTWidth = 32;
        inline constexpr unsigned int AerialPerspectiveLUTHeight = 32;
        inline constexpr unsigned int AerialPerspectiveLUTDepth = 32;

        // Maximum integration distance in kilometers.
        inline constexpr float AerialPerspectiveMaxDistanceKm = 10.0f;

        // Number of ray marching samples.
        inline constexpr int AerialPerspectiveSampleCount = 16;

        // Aerial perspective intensity multiplier.
        inline constexpr float AerialPerspectiveStrength = 1.0f;

        // =========================
        // World Scale
        // =========================

        inline constexpr float WorldUnitKm = 0.001f;

        inline constexpr float ReferenceLevel = -200.0f;

        // =========================
        // Planet
        // =========================

        inline constexpr float BottomRadiusKm = 6360.0f;
        inline constexpr float TopRadiusKm = 6420.0f;

        // =========================
        // Density
        // =========================

        inline constexpr float RayleighScaleHeightKm = 8.0f;
        inline constexpr float MieScaleHeightKm = 1.2f;

        // =========================
        // Ozone Density
        // =========================

        inline constexpr float OzoneCenterHeightKm = 25.0f;
        inline constexpr float OzoneHalfWidthKm = 15.0f;

        // =========================
        // Ozone Absorption
        // =========================
        
        // Absorption Coefficients (km^-1)
        inline constexpr float OzoneAbsorptionR = 0.000650f;
        inline constexpr float OzoneAbsorptionG = 0.001881f;
        inline constexpr float OzoneAbsorptionB = 0.000085f;

        // Ozone Absorption Multiplier
        inline constexpr float OzoneStrength = 1.0f;

        // =========================
        // Scattering / Extinction
        // =========================

        // Rayleigh Scattering Coefficients (km^-1)
        inline constexpr float RayleighScatteringR = 0.005802f;
        inline constexpr float RayleighScatteringG = 0.013558f;
        inline constexpr float RayleighScatteringB = 0.033100f;

        // Mie Scattering Coefficient (km^-1)
        inline constexpr float MieScattering = 0.003996f;

        // Mie Extinction Coefficient (km^-1)
        inline constexpr float MieExtinction = 0.004440f;

        // Mie Phase Function Anisotropy
        inline constexpr float MiePhaseG = 0.8f;

        // ==========================
        // Default Sun Direction
        // ==========================

        // Sunset
        inline constexpr float SunsetDirectionX = 0.8649f;
        inline constexpr float SunsetDirectionY = 0.0872f;
        inline constexpr float SunsetDirectionZ = 0.4943f;

        // Daytime
        inline constexpr float DaytimeDirectionX = 0.7f;
        inline constexpr float DaytimeDirectionY = 0.45f;
        inline constexpr float DaytimeDirectionZ = 0.4f;

        // ==========================
        // Runtime Sun Direction
        // ==========================

        inline constexpr bool DefaultSunset = false;

        inline float SunDirectionX =
            DefaultSunset ? SunsetDirectionX : DaytimeDirectionX;

        inline float SunDirectionY =
            DefaultSunset ? SunsetDirectionY : DaytimeDirectionY;

        inline float SunDirectionZ =
            DefaultSunset ? SunsetDirectionZ : DaytimeDirectionZ;

        // Atmospheric Sun Intensity
        inline constexpr float SunIntensity = 16.0f;

        // =========================
        // Sun Disk
        // =========================

        // Sun angular radius (degrees)
        inline constexpr float SunAngularRadiusDeg = 0.5f;

        // Sun disk HDR radiance
        inline constexpr float SunDiskRadiance = 24.0f;
    }

    // =========================
    // Lighting
    // =========================

    namespace Lighting
    {
        // Model Lighting
        inline constexpr float ModelLightIntensity = 2.3f;
        inline constexpr float ModelAmbientStrength = 0.3f;
    }

    namespace Aircraft
    {
        // =========================
        // Model
        // =========================

        inline constexpr float ModelScale = 1.2f;

        // =========================
        // Speed
        // =========================

        inline constexpr float MinSpeed = 50.0f;
        inline constexpr float MaxSpeed = 250.0f;

        inline constexpr float StartSpeed = MinSpeed;

        // =========================
        // Acceleration
        // =========================

        inline constexpr float Acceleration = 50.0f;
        inline constexpr float Deceleration = 75.0f;

        // =========================
        // Low Speed
        // =========================

        inline constexpr float LowSpeedThreshold = 70.0f;
    }

    namespace EnemyAI
    {
        // =========================
        // Initial Flight Settings
        // =========================

        inline constexpr float InitialSpeed = 70.0f;

        // =========================
        // Speed Control
        // =========================

        inline constexpr float PatrolSpeed = 75.0f;
        inline constexpr float SpeedResponseRange = 20.0f;

        // =========================
        // Steering Control
        // =========================

        inline constexpr float YawResponseDegrees = 50.0f;
        inline constexpr float PitchResponseDegrees = 30.0f;

        // =========================
        // Debug Settings
        // =========================

        inline constexpr bool PatrolOnly = true;
    }

    namespace Thruster
    {
        // =========================
        // Position
        // =========================

        inline constexpr float BackOffset = 2.65f;
        inline constexpr float SideOffset = 0.25f;
        inline constexpr float VerticalOffset = 0.4f;

        // =========================
        // Glow
        // =========================

        inline constexpr float GlowBaseSize = 0.26f;
        inline constexpr float GlowSpeedSize = 0.12f;

        inline constexpr float GlowBaseAlpha = 0.45f;
        inline constexpr float GlowSpeedAlpha = 0.65f;

        // =========================
        // Flame
        // =========================

        inline constexpr float FlameBaseWidth = 0.18f;
        inline constexpr float FlamePowerWidth = 0.06f;

        inline constexpr float FlameBaseLength = 0.55f;
        inline constexpr float FlamePowerLength = 1.0f;

        inline constexpr float FlameBaseAlpha = 0.20f;
        inline constexpr float FlamePowerAlpha = 0.60f;

        inline constexpr float FlamePositionOffset = 0.5f;
    }

    namespace HeatDistortion
    {
        inline constexpr bool Enabled = true;

        inline constexpr float BaseStrength = 0.0030f;
        inline constexpr float PowerStrength = 0.0090f;

        inline constexpr float BaseWidth = 0.40f;
        inline constexpr float PowerWidth = 0.20f;

        inline constexpr float BaseLength = 1.40f;
        inline constexpr float PowerLength = 2.40f;

        inline constexpr float PositionOffset = 0.25f;
    }

    namespace MotionBlur
    {
        // =========================
        // Terrain Motion Blur
        // =========================

        namespace Terrain
        {
            constexpr bool Enabled = true;

            // Blur Settings
            constexpr float Strength = 10.0f;
            constexpr float MaxBlurPixels = 40.0f;
            constexpr float MinBlurPixels = 0.75f;

            // FPS Correction
            constexpr float ReferenceFPS = 144.0f;

            // Debug
            constexpr bool DebugEnabled = false;
        }

        // =========================
        // Radial Blur
        // =========================

        namespace Radial
        {
            constexpr bool Enabled = false;

            constexpr float StartSpeed = 75.0f;
            constexpr float MaxSpeed = 250.0f;

            constexpr float Strength = 2.0f;
            constexpr float Radius = 0.1f;
        }
    }

    namespace WingtipVapor
    {
        // =========================
        // Wingtip Position
        // =========================

        inline constexpr float SideOffset = 1.95f;
        inline constexpr float BackOffset = 1.3f;
        inline constexpr float VerticalOffset = -0.34f;

        // =========================
        // Trail
        // =========================

        inline constexpr float Lifetime = 0.15f;
        inline constexpr float SampleInterval = 1.0f / 480.0f;

        // =========================
        // Appearance
        // =========================

        inline constexpr float StartWidth = 0.08f;
        inline constexpr float EndWidth = 0.28f;

        inline constexpr float MaxAlpha = 0.65f;

        // =========================
        // Emission Conditions
        // =========================

        inline constexpr float StartG = 6.0f;
        inline constexpr float MaxG = 9.0f;

        inline constexpr float StartSpeed = 150.0f;
        inline constexpr float MaxSpeed = 220.0f;

        // =========================
        // Emission Response
        // =========================

        inline constexpr float FadeInLambda = 3.5f;
        inline constexpr float FadeOutLambda = 4.5f;
    }

    namespace Shadow
    {
        inline constexpr bool Enabled = true;

        // =========================
        // Shadow Map Settings
        // =========================

        inline constexpr unsigned int Resolution = 3072;
        inline constexpr unsigned int CascadeCount = 3;

        // =========================
        // Cascade Settings
        // =========================

        inline constexpr float MaxShadowDistance = 2400.0f;

        inline constexpr float CascadeSplitRatios[CascadeCount] =
        {
            0.05f,
            0.3125f,
            1.00f
        };

        inline constexpr float CascadeBlendRatio = 0.25f;
        inline constexpr float DistanceFadeRatio = 0.20f;

        // 光源側の遮蔽物用描画範囲
        inline constexpr float CasterDepthPadding = 1000.0f;

        // =========================
        // Rasterizer Depth Bias
        // =========================

        inline constexpr int DepthBias = 64;
        inline constexpr float SlopeScaledDepthBias = 1.0f;
        inline constexpr float DepthBiasClamp = 0.0002f;

        // =========================
        // Receiver Bias
        // =========================

        inline constexpr float ReceiverBias = 0.000025f;
        inline constexpr float NormalBiasScale = 0.5f;

        // Model
        inline constexpr float ModelNormalBiasMultiplier = 2.0f;
        inline constexpr float ModelReceiverBiasMultiplier = 8.0f;

        // Terrain
        inline constexpr float TerrainNormalBiasMultiplier = 4.0f;
        inline constexpr float TerrainReceiverBiasMultiplier = 2.0f;

        // =========================
        // PCF Settings
        // =========================

        inline constexpr float ModelPCFRadius = 1.0f;

        inline constexpr float TerrainPCFRadii[CascadeCount] =
        {
            0.5f,
            1.0f,
            1.5f
        };

        // =========================
        // Optimization
        // =========================

        inline constexpr bool TerrainCullingEnabled = true;

        // =========================
        // Debug
        // =========================

        // 0 : 通常描画
        // 1 : カスケードの色分け
        // 2 : Shadow Factorの白黒表示
        inline constexpr int DebugMode = 0;

        // GPU Profiling
        inline constexpr bool EnableGPUProfiling = false;
        inline constexpr unsigned int GPUProfilingSampleCount = 120;
    }

    namespace HUD
    {
        inline constexpr float RadarScale = 0.5f;
        inline constexpr float RadarRadius = 78.0f;

        inline constexpr float LockMarkerScale = 1.3f;

        inline constexpr float SpeedScale = 0.75f;
        inline constexpr float DigitSpacing = 32.0f;
    }

    namespace Assets
    {
        namespace Effects
        {
            inline constexpr const wchar_t* ThrusterGlowTexture =
                L"Assets/Effects/ThrusterGlow.png";

            inline constexpr const wchar_t* ThrusterFlameTexture =
                L"Assets/Effects/ThrusterFlame.png";

            inline constexpr const wchar_t* HeatNoiseTexture =
                L"Assets/Effects/HeatNoise.png";
        }
    }
}