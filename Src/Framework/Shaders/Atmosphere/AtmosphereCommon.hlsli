#ifndef ATMOSPHERE_COMMON_HLSLI
#define ATMOSPHERE_COMMON_HLSLI

#include "SkyViewMapping.hlsli"

// ==========================
// Constant Buffer
// ==========================

cbuffer AtmosphereConstants : register(b0)
{
    row_major float4x4 InverseViewProjection;

    float4 CameraPosition;

    // x : World Unit Km
    // y : Reference Level
    // z : Bottom Radius Km
    // w : Top Radius Km
    float4 AtmosphereParameters;

    // x : Rayleigh Scale Height Km
    // y : Mie Scale Height Km
    // z : Ozone Center Height Km
    // w : Ozone Half Width Km
    float4 DensityParameters;

    // xyz : Rayleigh Scattering RGB
    // w   : Mie Extinction
    float4 ExtinctionParameters;
    
    // xyz : Sun Direction
    // w   : Sun Intensity
    float4 SunParameters;
    
    // x : Mie Scattering
    // y : Mie Phase G
    // z : Reserved
    // w : Reserved
    float4 ScatteringParameters;
    
    // xyz : Ozone Absorption RGB
    // w   : Ozone Strength
    float4 OzoneParameters;
    
    // x : LUT Width
    // y : LUT Height
    // z : LUT Ready
    // w : LUT Sample Count
    float4 TransmittanceLUTParameters;
    
    // x : Sky View LUT Width
    // y : Sky View LUT Height
    // z : Sky View LUT Ready
    // w : Sky View LUT Sample Count
    float4 SkyViewLUTParameters;
    
    // x : LUT Width
    // y : LUT Height
    // z : LUT Ready
    // w : Scattering Strength
    float4 MultiScatteringLUTParameters;

    // x : Direction Count
    // y : Ray Marching Sample Count
    // z : Reserved
    // w : Reserved
    float4 MultiScatteringSamplingParameters;
    
    // x : LUT Width
    // y : LUT Height
    // z : LUT Depth
    // w : Maximum Distance (km)
    float4 AerialPerspectiveLUTParameters;

    // x : Ray Marching Sample Count
    // y : Aerial Perspective Strength
    // z : LUT Ready
    // w : Current Slice Index
    float4 AerialPerspectiveSamplingParameters;
};

// ==========================
// Transmittance LUT Resources
// ==========================

Texture2D<float4>
    TransmittanceLUT : register(t7);

SamplerState
    TransmittanceLUTSampler : register(s7);

// ==========================
// Multi Scattering LUT Resources
// ==========================

Texture2D<float4>
    MultiScatteringLUT : register(t9);

SamplerState
    MultiScatteringLUTSampler : register(s9);

// ==========================
// LUT Settings
// ==========================

static const bool USE_TRANSMITTANCE_LUT = true;

// ==========================
// Atmosphere Parameters
// ==========================

#define WORLD_UNIT_KM    AtmosphereParameters.x
#define REFERENCE_LEVEL  AtmosphereParameters.y
#define BOTTOM_RADIUS_KM AtmosphereParameters.z
#define TOP_RADIUS_KM    AtmosphereParameters.w

// ==========================
// Density Parameters
// ==========================

#define RAYLEIGH_SCALE_HEIGHT_KM DensityParameters.x
#define MIE_SCALE_HEIGHT_KM      DensityParameters.y

// ==========================
// Extinction Parameters
// ==========================

#define RAYLEIGH_SCATTERING ExtinctionParameters.xyz
#define MIE_EXTINCTION      ExtinctionParameters.w

// ==========================
// Sun Parameters
// ==========================

#define SUN_DIRECTION SunParameters.xyz
#define SUN_INTENSITY SunParameters.w

// ==========================
// Scattering Parameters
// ==========================

#define MIE_SCATTERING ScatteringParameters.x
#define MIE_PHASE_G    ScatteringParameters.y
#define SUN_ANGULAR_RADIUS_DEG ScatteringParameters.z
#define SUN_DISK_RADIANCE       ScatteringParameters.w

// ==========================
// Ozone Parameters
// ==========================

#define OZONE_CENTER_HEIGHT_KM DensityParameters.z
#define OZONE_HALF_WIDTH_KM    DensityParameters.w

#define OZONE_ABSORPTION       OzoneParameters.xyz
#define OZONE_STRENGTH         OzoneParameters.w

// ==========================
// Transmittance LUT Parameters
// ==========================

#define TRANSMITTANCE_LUT_WIDTH \
    TransmittanceLUTParameters.x

#define TRANSMITTANCE_LUT_HEIGHT \
    TransmittanceLUTParameters.y

#define TRANSMITTANCE_LUT_READY \
    TransmittanceLUTParameters.z

#define TRANSMITTANCE_LUT_SAMPLE_COUNT \
    TransmittanceLUTParameters.w

// ==========================
// Sky View LUT Parameters
// ==========================

#define SKY_VIEW_LUT_WIDTH \
    SkyViewLUTParameters.x

#define SKY_VIEW_LUT_HEIGHT \
    SkyViewLUTParameters.y

#define SKY_VIEW_LUT_READY \
    SkyViewLUTParameters.z

#define SKY_VIEW_LUT_SAMPLE_COUNT \
    SkyViewLUTParameters.w

// ==========================
// Multi Scattering LUT Parameters
// ==========================

#define MULTI_SCATTERING_LUT_WIDTH \
    MultiScatteringLUTParameters.x

#define MULTI_SCATTERING_LUT_HEIGHT \
    MultiScatteringLUTParameters.y

#define MULTI_SCATTERING_LUT_READY \
    MultiScatteringLUTParameters.z

#define MULTI_SCATTERING_STRENGTH \
    MultiScatteringLUTParameters.w

// ==========================
// Multi Scattering Sampling Parameters
// ==========================

#define MULTI_SCATTERING_DIRECTION_COUNT \
    MultiScatteringSamplingParameters.x

#define MULTI_SCATTERING_SAMPLE_COUNT \
    MultiScatteringSamplingParameters.y

// ==========================
// Aerial Perspective LUT Parameters
// ==========================

#define AP_LUT_WIDTH \
    AerialPerspectiveLUTParameters.x

#define AP_LUT_HEIGHT \
    AerialPerspectiveLUTParameters.y

#define AP_LUT_DEPTH \
    AerialPerspectiveLUTParameters.z

#define AP_MAX_DISTANCE_KM \
    AerialPerspectiveLUTParameters.w

// ==========================
// Aerial Perspective Sampling Parameters
// ==========================

#define AP_SAMPLE_COUNT \
    AerialPerspectiveSamplingParameters.x

#define AP_STRENGTH \
    AerialPerspectiveSamplingParameters.y

#define AP_LUT_READY \
    AerialPerspectiveSamplingParameters.z

#define AP_SLICE_INDEX \
    AerialPerspectiveSamplingParameters.w

// ==========================
// Camera Altitude
// ==========================

float GetCameraAltitudeKm()
{
    float altitude =
        (CameraPosition.y - REFERENCE_LEVEL)
        * WORLD_UNIT_KM;

    return max(altitude, 0.0f);
}

// ==========================
// Horizon Radial Cosine
// ==========================

float GetHorizonRadialCosine(
    float altitudeKm
)
{
    return SkyMappingHorizonCosine(
        altitudeKm,
        BOTTOM_RADIUS_KM
    );
}
// ==========================
// Sky Background Minimum Y
// ==========================

float GetSkyBackgroundMinY(
    float altitudeKm
)
{
    return SkyMappingMinY(
        altitudeKm,
        BOTTOM_RADIUS_KM
    );
}

// ==========================
// Sky Background Direction
// ==========================

float3 GetSkyBackgroundDirection(
    float3 viewDirection,
    float altitudeKm
)
{
    return SkyMappingSafeDirection(
        viewDirection,
        altitudeKm,
        BOTTOM_RADIUS_KM
    );
}

// ==========================
// Planet Space
// ==========================

float3 GetPlanetCameraPosition()
{
    float altitude = GetCameraAltitudeKm();

    return float3(
        0.0f,
        BOTTOM_RADIUS_KM + altitude,
        0.0f
    );
}

// ==========================
// Atmosphere Top Ray Length
// ==========================

float GetAtmosphereTopRayLengthFrom(
    float altitudeKm,
    float radialCosine
)
{
    const float altitude =
        max(altitudeKm, 0.0f);

    const float radius =
        BOTTOM_RADIUS_KM + altitude;

    const float atmosphereHeight =
        TOP_RADIUS_KM - BOTTOM_RADIUS_KM;

    if (altitude >= atmosphereHeight)
    {
        return 0.0f;
    }

    const float mu =
        clamp(radialCosine, -1.0f, 1.0f);

    const float b =
        radius * mu;

    const float topDelta =
        (atmosphereHeight - altitude)
        * (TOP_RADIUS_KM + radius);

    const float topRoot =
        sqrt(max(b * b + topDelta, 0.0f));

    float distanceToTop;

    if (b >= 0.0f)
    {
        distanceToTop =
            topDelta /
            max(topRoot + b, 0.000001f);
    }
    else
    {
        distanceToTop =
            -b + topRoot;
    }

    return max(distanceToTop, 0.0f);
}

// ==========================
// Atmosphere Ray Length
// ==========================

float GetAtmosphereRayLengthFrom(
    float altitudeKm,
    float radialCosine,
    out bool hitGround
)
{
    hitGround = false;

    const float altitude =
        max(altitudeKm, 0.0f);

    const float radius =
        BOTTOM_RADIUS_KM + altitude;

    const float atmosphereHeight =
        TOP_RADIUS_KM - BOTTOM_RADIUS_KM;

    if (altitude >= atmosphereHeight)
    {
        return 0.0f;
    }

    const float mu =
        clamp(radialCosine, -1.0f, 1.0f);

    const float b =
        radius * mu;

    const float distanceToTop =
        GetAtmosphereTopRayLengthFrom(
            altitude,
            mu
        );

    // ==========================
    // Distance to Planet Ground
    // ==========================

    const float groundDelta =
        altitude *
        (2.0f * BOTTOM_RADIUS_KM + altitude);

    const float groundDiscriminant =
        b * b - groundDelta;

    if (b < 0.0f &&
        groundDiscriminant >= 0.0f)
    {
        const float distanceToGround =
            groundDelta /
            max(
                -b + sqrt(groundDiscriminant),
                0.000001f
            );

        hitGround = true;

        return max(distanceToGround, 0.0f);
    }

    return max(distanceToTop, 0.0f);
}

// ==========================
// Camera Atmosphere Ray Length
// ==========================

float GetAtmosphereRayLength(
    float3 rayDirection,
    out bool hitGround
)
{
    return GetAtmosphereRayLengthFrom(
        GetCameraAltitudeKm(),
        rayDirection.y,
        hitGround
    );
}

// ==========================
// Altitude Along Ray
// ==========================

float GetAltitudeAlongRayKm(
    float startAltitudeKm,
    float radialCosine,
    float distanceKm
)
{
    const float radius =
        BOTTOM_RADIUS_KM + startAltitudeKm;

    const float radiusDelta =
        startAltitudeKm *
        (2.0f * BOTTOM_RADIUS_KM + startAltitudeKm);

    const float delta =
        radiusDelta
        + 2.0f * radius * radialCosine * distanceKm
        + distanceKm * distanceKm;

    const float sampleRadius = sqrt(
        max(
            BOTTOM_RADIUS_KM * BOTTOM_RADIUS_KM + delta,
            0.0f
        )
    );

    const float altitude =
        delta /
        max(
            sampleRadius + BOTTOM_RADIUS_KM,
            0.000001f
        );

    return max(altitude, 0.0f);
}

// ==========================
// Ozone Density
// ==========================

float GetOzoneDensity(float altitudeKm)
{
    const float distanceFromCenter =
        abs(
            altitudeKm
            - OZONE_CENTER_HEIGHT_KM
        );

    const float halfWidth =
        max(
            OZONE_HALF_WIDTH_KM,
            0.000001f
        );

    const float density =
        1.0f - distanceFromCenter / halfWidth;

    return saturate(density);
}

// ==========================
// Atmosphere Density
// ==========================

float3 GetAtmosphereDensity(float altitudeKm)
{
    altitudeKm = max(altitudeKm, 0.0f);

    const float atmosphereHeight =
        TOP_RADIUS_KM - BOTTOM_RADIUS_KM;

    if (altitudeKm >= atmosphereHeight)
    {
        return float3(0.0f, 0.0f, 0.0f);
    }

    const float rayleighDensity = exp(
        -altitudeKm / RAYLEIGH_SCALE_HEIGHT_KM
    );

    const float mieDensity = exp(
        -altitudeKm / MIE_SCALE_HEIGHT_KM
    );

    const float ozoneDensity =
        GetOzoneDensity(altitudeKm);

    return float3(
        rayleighDensity,
        mieDensity,
        ozoneDensity
    );
}

// ==========================
// Integrated Density
// ==========================

float3 IntegrateAtmosphereDensity(
    float startAltitudeKm,
    float radialCosine,
    float rayLengthKm,
    int sampleCount
)
{
    if (rayLengthKm <= 0.0f ||
        sampleCount <= 0)
    {
        return float3(0.0f, 0.0f, 0.0f);
    }

    const float stepLength =
        rayLengthKm / (float) sampleCount;

    float3 integratedDensity =
        float3(0.0f, 0.0f, 0.0f);

    [loop]
    for (int i = 0; i < sampleCount; ++i)
    {
        const float sampleDistance =
            ((float) i + 0.5f) * stepLength;

        const float sampleAltitude =
            GetAltitudeAlongRayKm(
                startAltitudeKm,
                radialCosine,
                sampleDistance
            );

        const float3 density =
            GetAtmosphereDensity(
                sampleAltitude
            );

        integratedDensity +=
            density * stepLength;
    }

    return integratedDensity;
}

// ==========================
// Optical Depth
// ==========================

float3 GetOpticalDepth(
    float3 integratedDensity
)
{
    const float3 rayleighOpticalDepth =
        RAYLEIGH_SCATTERING
        * integratedDensity.x;

    const float3 mieOpticalDepth =
        MIE_EXTINCTION
        * integratedDensity.y;

    const float3 ozoneOpticalDepth =
        OZONE_ABSORPTION
        * integratedDensity.z
        * OZONE_STRENGTH;

    return
        rayleighOpticalDepth
        + mieOpticalDepth
        + ozoneOpticalDepth;
}

// ==========================
// Transmittance
// ==========================

float3 GetTransmittance(
    float3 integratedDensity
)
{
    const float3 opticalDepth =
        GetOpticalDepth(
            integratedDensity
        );

    return exp(-opticalDepth);
}

// ==========================
// LUT UV Conversion
// ==========================

float UnitToTexelUV(
    float value,
    float textureSize
)
{
    return
        (0.5f + saturate(value)
        * (textureSize - 1.0f))
        / textureSize;
}

float TexelUVToUnit(
    float uv,
    float textureSize
)
{
    return saturate(
        (uv * textureSize - 0.5f)
        / max(textureSize - 1.0f, 1.0f)
    );
}

// ==========================
// Decode Transmittance LUT UV
// ==========================

void DecodeTransmittanceLUTUV(
    float2 uv,
    out float altitudeKm,
    out float radialCosine,
    out float rayLengthKm
)
{
    // ==========================
    // Texel UV -> Unit Coordinates
    // ==========================

    const float xMu =
        TexelUVToUnit(
            uv.x,
            TRANSMITTANCE_LUT_WIDTH
        );

    const float xR =
        TexelUVToUnit(
            uv.y,
            TRANSMITTANCE_LUT_HEIGHT
        );

    // ==========================
    // Atmosphere Geometry
    // ==========================

    const float bottomRadius =
        BOTTOM_RADIUS_KM;

    const float topRadius =
        TOP_RADIUS_KM;

    const float atmosphereHeight =
        topRadius - bottomRadius;

    const float H =
        sqrt(
            atmosphereHeight
            * (topRadius + bottomRadius)
        );

    // ==========================
    // Radius and Altitude
    // ==========================

    const float rho =
        H * xR;

    const float radius =
        sqrt(
            bottomRadius * bottomRadius
            + rho * rho
        );

    altitudeKm =
        clamp(
            (rho * rho) /
            (radius + bottomRadius),
            0.0f,
            atmosphereHeight
        );

    // ==========================
    // Ray Length Range
    // ==========================

    const float dMin =
        max(
            atmosphereHeight - altitudeKm,
            0.0f
        );

    const float dMax =
        rho + H;

    rayLengthKm =
        lerp(
            dMin,
            dMax,
            xMu
        );

    // ==========================
    // Radial Cosine
    // ==========================

    if (rayLengthKm <= 0.000001f)
    {
        radialCosine = 1.0f;
        return;
    }

    const float topDelta =
        dMin * (topRadius + radius);

    radialCosine =
        clamp(
            (
                topDelta -
                rayLengthKm * rayLengthKm
            )
            /
            (2.0f * radius * rayLengthKm),
            -1.0f,
            1.0f
        );
}

// ==========================
// Encode Transmittance LUT UV
// ==========================

float2 EncodeTransmittanceLUTUV(
    float altitudeKm,
    float rayLengthKm
)
{
    // ==========================
    // Atmosphere Geometry
    // ==========================

    const float bottomRadius =
        BOTTOM_RADIUS_KM;

    const float topRadius =
        TOP_RADIUS_KM;

    const float atmosphereHeight =
        topRadius - bottomRadius;

    const float altitude =
        clamp(
            altitudeKm,
            0.0f,
            atmosphereHeight
        );

    const float H =
        sqrt(
            atmosphereHeight
            * (topRadius + bottomRadius)
        );

    // ==========================
    // Distance to Horizon
    // ==========================

    const float rho =
        sqrt(
            max(
                altitude
                * (2.0f * bottomRadius + altitude),
                0.0f
            )
        );

    // ==========================
    // Ray Length Range
    // ==========================

    const float dMin =
        atmosphereHeight - altitude;

    const float dMax =
        rho + H;

    // ==========================
    // Unit Coordinates
    // ==========================

    const float xMu =
        saturate(
            (rayLengthKm - dMin)
            / max(dMax - dMin, 0.000001f)
        );

    const float xR =
        saturate(
            rho / max(H, 0.000001f)
        );

    // ==========================
    // Unit Coordinates -> Texel UV
    // ==========================

    return float2(
        UnitToTexelUV(
            xMu,
            TRANSMITTANCE_LUT_WIDTH
        ),
        UnitToTexelUV(
            xR,
            TRANSMITTANCE_LUT_HEIGHT
        )
    );
}

// ==========================
// Sample Transmittance LUT
// ==========================

float3 SampleTransmittanceLUT(
    float altitudeKm,
    float rayLengthKm
)
{
    if (rayLengthKm <= 0.0f)
    {
        return float3(1.0f, 1.0f, 1.0f);
    }

    const float2 uv =
        EncodeTransmittanceLUTUV(
            altitudeKm,
            rayLengthKm
        );

    const float3 transmittance =
        TransmittanceLUT.SampleLevel(
            TransmittanceLUTSampler,
            uv,
            0.0f
        ).rgb;

    return saturate(transmittance);
}

// ==========================
// Transmittance To Atmosphere Top
// ==========================

float3 GetTransmittanceToTop(
    float altitudeKm,
    float radialCosine,
    float rayLengthKm,
    int sampleCount
)
{
    // ==========================
    // LUT Path
    // ==========================

    [branch]
    if (USE_TRANSMITTANCE_LUT &&
        TRANSMITTANCE_LUT_READY > 0.5f)
    {
        return SampleTransmittanceLUT(
            altitudeKm,
            rayLengthKm
        );
    }

    // ==========================
    // Ray Marching Fallback
    // ==========================

    const float3 integratedDensity =
        IntegrateAtmosphereDensity(
            altitudeKm,
            radialCosine,
            rayLengthKm,
            sampleCount
        );

    return GetTransmittance(
        integratedDensity
    );
}

// ==========================
// Sky View LUT Basis
// ==========================

void GetSkyViewBasis(
    out float2 sunForward,
    out float2 sunSide
)
{
    SkyMappingBasis(
        SUN_DIRECTION,
        sunForward,
        sunSide
    );
}

// ==========================
// Decode Sky View LUT UV
// ==========================

float3 DecodeSkyViewLUTUV(
    float2 uv,
    float altitudeKm
)
{
    const float PI = 3.14159265359f;
    const float HALF_PI = PI * 0.5f;

    // ==========================
    // Texel UV -> Unit Coordinates
    // ==========================

    const float u =
        TexelUVToUnit(
            uv.x,
            SKY_VIEW_LUT_WIDTH
        );

    const float v =
        TexelUVToUnit(
            uv.y,
            SKY_VIEW_LUT_HEIGHT
        );

    // ==========================
    // Azimuth
    // ==========================

    const float azimuth =
        u * PI;

    // ==========================
    // Horizon Elevation
    // ==========================

    const float horizonY =
        GetSkyBackgroundMinY(
            altitudeKm
        );

    const float horizonElevation =
        asin(
            clamp(
                horizonY,
                -1.0f,
                1.0f
            )
        );

    // ==========================
    // Nonlinear Elevation
    // ==========================

    const float t =
        1.0f - v;

    const float elevation =
        lerp(
            horizonElevation,
            HALF_PI,
            t * t
        );

    // ==========================
    // Sun-relative Basis
    // ==========================

    float2 sunForward;
    float2 sunSide;

    GetSkyViewBasis(
        sunForward,
        sunSide
    );

    // ==========================
    // Horizontal Direction
    // ==========================

    const float2 horizontalDirection =
        sunForward * cos(azimuth)
        + sunSide * sin(azimuth);

    const float horizontalScale =
        max(
            cos(elevation),
            0.0f
        );

    // ==========================
    // Reconstruct View Direction
    // ==========================

    const float3 viewDirection =
        float3(
            horizontalDirection.x
                * horizontalScale,

            sin(elevation),

            horizontalDirection.y
                * horizontalScale
        );

    return normalize(viewDirection);
}

// ==========================
// Encode Sky View LUT UV
// ==========================

float2 EncodeSkyViewLUTUV(
    float3 viewDirection,
    float altitudeKm
)
{
    return SkyMappingEncodeUV(
        viewDirection,
        altitudeKm,
        BOTTOM_RADIUS_KM,
        SUN_DIRECTION,

        float2(
            SKY_VIEW_LUT_WIDTH,
            SKY_VIEW_LUT_HEIGHT
        )
    );
}

// ==========================
// Encode Multi Scattering LUT UV
// ==========================

float2 EncodeMultiScatteringLUTUV(
    float altitudeKm,
    float sunZenithCosine
)
{
    const float atmosphereHeight =
        TOP_RADIUS_KM - BOTTOM_RADIUS_KM;

    // ==========================
    // Sun Zenith Cosine
    // ==========================

    const float u =
        saturate(
            sunZenithCosine * 0.5f + 0.5f
        );

    // ==========================
    // Altitude
    // ==========================

    const float v =
        saturate(
            altitudeKm /
            max(atmosphereHeight, 0.000001f)
        );

    // ==========================
    // Unit Coordinates -> Texel UV
    // ==========================

    return float2(
        UnitToTexelUV(
            u,
            MULTI_SCATTERING_LUT_WIDTH
        ),
        UnitToTexelUV(
            v,
            MULTI_SCATTERING_LUT_HEIGHT
        )
    );
}

// ==========================
// Decode Multi Scattering LUT UV
// ==========================

void DecodeMultiScatteringLUTUV(
    float2 uv,
    out float altitudeKm,
    out float sunZenithCosine
)
{
    const float atmosphereHeight =
        TOP_RADIUS_KM - BOTTOM_RADIUS_KM;

    // ==========================
    // Texel UV -> Unit Coordinates
    // ==========================

    const float u =
        TexelUVToUnit(
            uv.x,
            MULTI_SCATTERING_LUT_WIDTH
        );

    const float v =
        TexelUVToUnit(
            uv.y,
            MULTI_SCATTERING_LUT_HEIGHT
        );

    // ==========================
    // Reconstruct Parameters
    // ==========================

    sunZenithCosine =
        u * 2.0f - 1.0f;

    altitudeKm =
        v * atmosphereHeight;
}

// ==========================
// Encode Aerial Perspective Distance
// ==========================

float EncodeAerialPerspectiveDistance(
    float distanceKm
)
{
    const float maxDistance =
        max(
            AP_MAX_DISTANCE_KM,
            0.000001f
        );

    const float normalizedDistance =
        saturate(
            distanceKm / maxDistance
        );

    return sqrt(normalizedDistance);
}

// ==========================
// Decode Aerial Perspective Distance
// ==========================

float DecodeAerialPerspectiveDistance(
    float normalizedW
)
{
    const float w =
        saturate(normalizedW);

    const float maxDistance =
        max(
            AP_MAX_DISTANCE_KM,
            0.000001f
        );

    return w * w * maxDistance;
}

// ==========================
// Get Aerial Perspective Slice Distance
// ==========================

float GetAerialPerspectiveSliceDistanceKm(
    int sliceIndex
)
{
    const int depth =
        max((int) AP_LUT_DEPTH, 2);

    const int index =
        clamp(
            sliceIndex,
            0,
            depth - 1
        );

    const float normalizedW =
        (float) index /
        (float) (depth - 1);

    return DecodeAerialPerspectiveDistance(
        normalizedW
    );
}

// ==========================
// Encode Aerial Perspective LUT UVW
// ==========================

float3 EncodeAerialPerspectiveLUTUVW(
    float2 screenUV,
    float distanceKm
)
{
    // ==========================
    // Screen Coordinates
    // ==========================

    const float2 uv =
        saturate(screenUV);

    // ==========================
    // Non-linear Distance
    // ==========================

    const float normalizedW =
        EncodeAerialPerspectiveDistance(
            distanceKm
        );

    // ==========================
    // Texel Center Correction
    // ==========================

    const float w =
        UnitToTexelUV(
            normalizedW,
            AP_LUT_DEPTH
        );

    return float3(
        uv,
        w
    );
}

// ==========================
// Decode Aerial Perspective LUT UVW
// ==========================

void DecodeAerialPerspectiveLUTUVW(
    float3 uvw,
    out float2 screenUV,
    out float distanceKm
)
{
    // ==========================
    // Screen Coordinates
    // ==========================

    screenUV =
        saturate(uvw.xy);

    // ==========================
    // Remove Texel Center Correction
    // ==========================

    const float normalizedW =
        TexelUVToUnit(
            uvw.z,
            AP_LUT_DEPTH
        );

    // ==========================
    // Reconstruct Distance
    // ==========================

    distanceKm =
        DecodeAerialPerspectiveDistance(
            normalizedW
        );
}

// ==========================
// Multi Scattering Sun Direction
// ==========================

float3 GetMultiScatteringSunDirection(
    float sunZenithCosine
)
{
    const float mu =
        clamp(
            sunZenithCosine,
            -1.0f,
            1.0f
        );

    const float horizontalScale =
        sqrt(
            max(
                1.0f - mu * mu,
                0.0f
            )
        );

    return float3(
        horizontalScale,
        mu,
        0.0f
    );
}

// ==========================
// Fibonacci Sphere Sampling
// ==========================

float3 GetSphereSampleDirection(
    int sampleIndex,
    int sampleCount
)
{
    const float GOLDEN_ANGLE =
        2.39996322973f;

    const float count =
        max((float) sampleCount, 1.0f);

    const float index =
        (float) sampleIndex;

    // ==========================
    // Uniform Vertical Distribution
    // ==========================

    const float y =
        1.0f -
        2.0f * (index + 0.5f) / count;

    // ==========================
    // Horizontal Radius
    // ==========================

    const float radius =
        sqrt(
            max(
                1.0f - y * y,
                0.0f
            )
        );

    // ==========================
    // Golden Angle Rotation
    // ==========================

    const float angle =
        index * GOLDEN_ANGLE;

    // ==========================
    // Sample Direction
    // ==========================

    return float3(
        radius * cos(angle),
        y,
        radius * sin(angle)
    );
}

// ==========================
// Atmospheric Scattering Coefficient
// ==========================

float3 GetScatteringCoefficient(float3 density)
{
    const float3 rayleighScattering =
        RAYLEIGH_SCATTERING * density.x;

    const float3 mieScattering =
        MIE_SCATTERING * density.y;

    return
        rayleighScattering +
        mieScattering;
}

// ==========================
// Scattering Segment Weight
// ==========================

float GetScatteringSegmentWeight(
    float opticalThickness,
    float segmentTransmittance,
    float stepLength
)
{
    // Stable approximation for small optical depth.
    if (opticalThickness < 0.001f)
    {
        return stepLength *
            (
                1.0f
                - opticalThickness * 0.5f
                + opticalThickness *
                  opticalThickness / 6.0f
            );
    }

    return stepLength *
        (1.0f - segmentTransmittance)
        / opticalThickness;
}

// ==========================
// RGB Scattering Segment Weight
// ==========================

float3 GetScatteringSegmentWeightRGB(
    float3 opticalThickness,
    float3 segmentTransmittance,
    float stepLength
)
{
    return float3(
        GetScatteringSegmentWeight(
            opticalThickness.r,
            segmentTransmittance.r,
            stepLength
        ),

        GetScatteringSegmentWeight(
            opticalThickness.g,
            segmentTransmittance.g,
            stepLength
        ),

        GetScatteringSegmentWeight(
            opticalThickness.b,
            segmentTransmittance.b,
            stepLength
        )
    );
}

// ==========================
// Integrate Multi Scattering Ray
// ==========================

void IntegrateMultiScatteringRay(
    float altitudeKm,
    float3 rayDirection,
    float3 sunDirection,
    int sampleCount,
    out float3 scatteredRadiance,
    out float3 scatteringFactor
)
{
    const float PI = 3.14159265359f;

    const float ISOTROPIC_PHASE =
        1.0f / (4.0f * PI);

    const int FALLBACK_SUN_SAMPLE_COUNT = 8;

    // ==========================
    // Initialize Outputs
    // ==========================

    scatteredRadiance = float3(0, 0, 0);
    scatteringFactor = float3(0, 0, 0);

    if (sampleCount <= 0)
    {
        return;
    }

    // ==========================
    // Starting Altitude
    // ==========================

    const float atmosphereHeight =
        TOP_RADIUS_KM - BOTTOM_RADIUS_KM;

    const float altitude =
        clamp(
            altitudeKm,
            0.001f,
            atmosphereHeight - 0.001f
        );

    // ==========================
    // Ray Length
    // ==========================

    bool hitGround = false;

    const float rayLength =
        GetAtmosphereRayLengthFrom(
            altitude,
            rayDirection.y,
            hitGround
        );

    if (rayLength <= 0.000001f)
    {
        return;
    }

    // ==========================
    // Starting Position
    // ==========================

    const float3 startPosition =
        float3(
            0.0f,
            BOTTOM_RADIUS_KM + altitude,
            0.0f
        );

    const float stepLength =
        rayLength / (float) sampleCount;

    float3 throughput =
        float3(1.0f, 1.0f, 1.0f);

    // ==========================
    // Ray Marching
    // ==========================

    [loop]
    for (int i = 0; i < sampleCount; ++i)
    {
        // ==========================
        // Sample Position
        // ==========================

        const float sampleDistance =
            ((float) i + 0.5f) *
            stepLength;

        const float sampleAltitude =
            GetAltitudeAlongRayKm(
                altitude,
                rayDirection.y,
                sampleDistance
            );

        const float3 samplePosition =
            startPosition +
            rayDirection * sampleDistance;

        const float3 sampleUp =
            normalize(samplePosition);

        // ==========================
        // Atmospheric Medium
        // ==========================

        const float3 density =
            GetAtmosphereDensity(
                sampleAltitude
            );

        const float3 scattering =
            GetScatteringCoefficient(
                density
            );

        const float3 opticalThickness =
            GetOpticalDepth(
                density * stepLength
            );

        const float3 segmentTransmittance =
            exp(-opticalThickness);

        const float3 segmentWeight =
            GetScatteringSegmentWeightRGB(
                opticalThickness,
                segmentTransmittance,
                stepLength
            );

        // ==========================
        // Multiple Scattering Factor
        // ==========================

        scatteringFactor +=
            throughput *
            scattering *
            segmentWeight;

        // ==========================
        // Sun Ray
        // ==========================

        const float sunRadialCosine =
            clamp(
                dot(sampleUp, sunDirection),
                -1.0f,
                1.0f
            );

        bool sunHitGround = false;

        const float sunRayLength =
            GetAtmosphereRayLengthFrom(
                sampleAltitude,
                sunRadialCosine,
                sunHitGround
            );

        // ==========================
        // Direct In-scattering
        // ==========================

        if (!sunHitGround)
        {
            const float3 sunTransmittance =
                GetTransmittanceToTop(
                    sampleAltitude,
                    sunRadialCosine,
                    sunRayLength,
                    FALLBACK_SUN_SAMPLE_COUNT
                );

            const float3 source =
                sunTransmittance *
                scattering *
                ISOTROPIC_PHASE;

            scatteredRadiance +=
                throughput *
                source *
                segmentWeight;
        }

        // ==========================
        // Update Throughput
        // ==========================

        throughput *= segmentTransmittance;
    }
}

// ==========================
// Compute Multiple Scattering
// ==========================

float3 ComputeMultiScattering(
    float altitudeKm,
    float sunZenithCosine,
    int directionCount,
    int sampleCount
)
{
    directionCount = max(directionCount, 1);
    sampleCount = max(sampleCount, 1);

    // ==========================
    // Sun Direction
    // ==========================

    const float3 sunDirection =
        GetMultiScatteringSunDirection(
            sunZenithCosine
        );

    // ==========================
    // Accumulation
    // ==========================

    float3 radianceSum =
        float3(0, 0, 0);

    float3 factorSum =
        float3(0, 0, 0);

    // ==========================
    // Sphere Integration
    // ==========================

    [loop]
    for (int i = 0; i < directionCount; ++i)
    {
        const float3 rayDirection =
            GetSphereSampleDirection(
                i,
                directionCount
            );

        float3 scatteredRadiance;
        float3 scatteringFactor;

        IntegrateMultiScatteringRay(
            altitudeKm,
            rayDirection,
            sunDirection,
            sampleCount,
            scatteredRadiance,
            scatteringFactor
        );

        radianceSum += scatteredRadiance;
        factorSum += scatteringFactor;
    }

    // ==========================
    // Average Over the Sphere
    // ==========================

    const float inverseCount =
        1.0f / (float) directionCount;

    const float3 L2 =
        radianceSum * inverseCount;

    const float3 Fms =
        factorSum * inverseCount;

    // ==========================
    // Numerical Safety
    // ==========================

    const float3 safeFactor =
        clamp(
            Fms,
            0.0f,
            0.99f
        );

    // ==========================
    // Infinite Scattering Approximation
    // ==========================

    const float3 PsiMS =
        L2 /
        (1.0f - safeFactor);

    return max(PsiMS, 0.0f);
}

// ==========================
// Sample Multi Scattering LUT
// ==========================

float3 SampleMultiScatteringLUT(
    float altitudeKm,
    float sunZenithCosine
)
{
    // ==========================
    // Check LUT Availability
    // ==========================

    [branch]
    if (MULTI_SCATTERING_LUT_READY < 0.5f ||
        MULTI_SCATTERING_STRENGTH <= 0.0f)
    {
        return float3(0.0f, 0.0f, 0.0f);
    }

    // ==========================
    // Encode LUT Coordinates
    // ==========================

    const float2 uv =
        EncodeMultiScatteringLUTUV(
            altitudeKm,
            sunZenithCosine
        );

    // ==========================
    // Sample LUT
    // ==========================

    const float4 lutValue =
        MultiScatteringLUT.SampleLevel(
            MultiScatteringLUTSampler,
            uv,
            0.0f
        );

    // ==========================
    // Validate Sample
    // ==========================

    if (lutValue.a < 0.999f)
    {
        return float3(0.0f, 0.0f, 0.0f);
    }

    // ==========================
    // Multiple Scattering
    // ==========================

    return max(lutValue.rgb, 0.0f)
        * MULTI_SCATTERING_STRENGTH;
}

// ==========================
// Rayleigh Phase Function
// ==========================

float GetRayleighPhase(float cosTheta)
{
    const float PI = 3.14159265359f;

    cosTheta =
        clamp(cosTheta, -1.0f, 1.0f);

    return
        (3.0f / (16.0f * PI))
        * (1.0f + cosTheta * cosTheta);
}

// ==========================
// Mie Phase Function
// ==========================

float GetMiePhase(float cosTheta)
{
    const float PI = 3.14159265359f;

    const float g = clamp(MIE_PHASE_G, -0.999f, 0.999f);
    const float gg = g * g;

    cosTheta = clamp(cosTheta, -1.0f, 1.0f);

    const float denom =
        1.0f + gg - 2.0f * g * cosTheta;

    return
        (1.0f - gg)
        / (4.0f * PI * pow(max(denom, 0.000001f), 1.5f));
}

// ==========================
// Single Scattering
// ==========================

float3 ComputeSkyScatteringAndTransmittance(
    float3 viewDirection,
    float rayLengthKm,
    int viewSampleCount,
    int sunSampleCount,
    out float3 endTransmittance
)
{
    // ==========================
    // Initialize Transmittance
    // ==========================

    endTransmittance =
    float3(1.0f, 1.0f, 1.0f);
    
    if (rayLengthKm <= 0.0f ||
        viewSampleCount <= 0 ||
        sunSampleCount <= 0)
    {
        return float3(0.0f, 0.0f, 0.0f);
    }

    // ==========================
    // Initial Parameters
    // ==========================

    const float cameraAltitude =
        GetCameraAltitudeKm();

    const float3 planetCameraPosition =
        GetPlanetCameraPosition();

    const float3 sunDirection =
        normalize(SUN_DIRECTION);

    // Scattering angle:
    // incoming sunlight direction -> outgoing camera direction
    const float cosTheta =
        dot(viewDirection, sunDirection);

    const float rayleighPhase =
        GetRayleighPhase(cosTheta);

    const float miePhase =
        GetMiePhase(cosTheta);

    float3 viewIntegratedDensity =
        float3(0.0f, 0.0f, 0.0f);

    float3 rayleighSum =
        float3(0.0f, 0.0f, 0.0f);

    float3 mieSum =
        float3(0.0f, 0.0f, 0.0f);
    
    float3 multiScatteringSum =
        float3(0.0f, 0.0f, 0.0f);

    // ==========================
    // View Ray Marching
    // ==========================

    [loop]
    for (int i = 0; i < viewSampleCount; ++i)
    {
        const float t0 =
            (float) i / (float) viewSampleCount;

        const float t1 =
            (float) (i + 1) / (float) viewSampleCount;

        const float segmentStart =
            t0 * t0 * rayLengthKm;

        const float segmentEnd =
            t1 * t1 * rayLengthKm;

        const float stepLength =
            segmentEnd - segmentStart;

        const float sampleDistance =
            (segmentStart + segmentEnd) * 0.5f;

        // ==========================
        // Sample Altitude / Density
        // ==========================

        const float sampleAltitude =
            GetAltitudeAlongRayKm(
                cameraAltitude,
                viewDirection.y,
                sampleDistance
            );

        const float3 density =
            GetAtmosphereDensity(
                sampleAltitude
            );

        const float3 segmentDensity =
            density * stepLength;

        const float3 viewDensityToSample =
            viewIntegratedDensity
            + segmentDensity * 0.5f;

        // ==========================
        // Sample Position
        // ==========================

        const float3 samplePosition =
            planetCameraPosition
            + viewDirection * sampleDistance;

        const float3 sampleUp =
            normalize(samplePosition);

        const float sunRadialCosine =
            clamp(
                dot(sampleUp, sunDirection),
                -1.0f,
                1.0f
            );

        // ==========================
        // Sun Ray Length
        // ==========================

        bool sunHitGround = false;

        const float sunRayLength =
            GetAtmosphereRayLengthFrom(
                sampleAltitude,
                sunRadialCosine,
                sunHitGround
            );

        // ==========================
        // View Transmittance
        // ==========================

        const float3 viewTransmittance =
        GetTransmittance(
            viewDensityToSample
        );
        
        // ==========================
        // Sun Transmittance
        // ==========================

        if (!sunHitGround)
        {
        // ==========================
        // Sun Transmittance
        // ==========================

            const float3 sunTransmittance =
        GetTransmittanceToTop(
            sampleAltitude,
            sunRadialCosine,
            sunRayLength,
            sunSampleCount
        );

        // ==========================
        // Combined Transmittance
        // ==========================

            const float3 transmittance =
        viewTransmittance
        * sunTransmittance;

        // ==========================
        // Rayleigh Contribution
        // ==========================

            rayleighSum +=
        transmittance
        * density.x
        * stepLength;

        // ==========================
        // Mie Contribution
        // ==========================

            mieSum +=
        transmittance
        * density.y
        * stepLength;
        }

    // ==========================
    // Multiple Scattering
    // ==========================

        const float3 psiMS =
    SampleMultiScatteringLUT(
        sampleAltitude,
        sunRadialCosine
    );

        const float3 scatteringCoefficient =
    GetScatteringCoefficient(
        density
    );

        multiScatteringSum +=
    viewTransmittance *
    psiMS *
    scatteringCoefficient *
    stepLength;
        
    // ==========================
    // Update Integrated Density
    // ==========================
        
        viewIntegratedDensity +=
            segmentDensity;
    }
    
    // ==========================
    // End Point Transmittance
    // ==========================

    endTransmittance =
    GetTransmittance(
        viewIntegratedDensity
    );

    // ==========================
    // Single Scattering
    // ==========================
    
        const float3 singleScattering =
        rayleighSum *
        RAYLEIGH_SCATTERING *
        rayleighPhase
    
        +
    
        mieSum *
        MIE_SCATTERING *
        miePhase;
    
    // ==========================
    // Total Atmospheric Scattering
    // ==========================
    
        const float3 totalScattering =
        singleScattering +
        multiScatteringSum;
    
    // ==========================
    // Apply Sun Intensity
    // ==========================
    
        return max(
        totalScattering * SUN_INTENSITY,
        0.0f
    );
}

// ==========================
// Compute Sky Scattering
// ==========================

float3 ComputeSkyScattering(
    float3 viewDirection,
    float rayLengthKm,
    int viewSampleCount,
    int sunSampleCount
)
{
    float3 unusedTransmittance;

    return ComputeSkyScatteringAndTransmittance(
        viewDirection,
        rayLengthKm,
        viewSampleCount,
        sunSampleCount,
        unusedTransmittance
    );
}

// ==========================
// Aerial Perspective Result
// ==========================

struct AerialPerspectiveResult
{
    float3 inScattering;
    float3 transmittance;
};

// ==========================
// Compute Aerial Perspective
// ==========================

// ==========================
// Compute Aerial Perspective
// ==========================

AerialPerspectiveResult ComputeAerialPerspective(
    float3 viewDirection,
    float distanceKm,
    int viewSampleCount,
    int sunSampleCount
)
{
    // ==========================
    // Initialize Result
    // ==========================

    AerialPerspectiveResult result;

    result.inScattering =
        float3(0.0f, 0.0f, 0.0f);

    result.transmittance =
        float3(1.0f, 1.0f, 1.0f);

    if (distanceKm <= 0.000001f)
    {
        return result;
    }

    viewSampleCount = max(viewSampleCount, 1);
    sunSampleCount = max(sunSampleCount, 1);

    // ==========================
    // Camera Altitude
    // ==========================

    const float cameraAltitude =
        GetCameraAltitudeKm();

    // ==========================
    // Atmosphere Boundary
    // ==========================

    bool hitGround = false;

    const float atmosphereRayLength =
        GetAtmosphereRayLengthFrom(
            cameraAltitude,
            viewDirection.y,
            hitGround
        );

    // ==========================
    // Finite Ray Length
    // ==========================

    const float rayLength =
        min(
            distanceKm,
            atmosphereRayLength
        );

    if (rayLength <= 0.000001f)
    {
        return result;
    }

    // ==========================
    // Integrated Scattering
    // and Transmittance
    // ==========================

    float3 endTransmittance;

    result.inScattering =
        ComputeSkyScatteringAndTransmittance(
            viewDirection,
            rayLength,
            viewSampleCount,
            sunSampleCount,
            endTransmittance
        );

    result.transmittance =
        endTransmittance;

    return result;
}

// ==========================
// Apply Aerial Perspective
// ==========================

float3 ApplyAerialPerspective(
    float3 objectColor,
    AerialPerspectiveResult atmosphere
)
{
    return
        objectColor *
        atmosphere.transmittance
        +
        atmosphere.inScattering;
}

// ==========================
// Sun Disk
// ==========================

float3 ComputeSunDisk(
    float3 viewDirection,
    float rayLengthKm,
    bool hitGround,
    int sampleCount
)
{
    const float3 sunDirection =
        normalize(SUN_DIRECTION);

    // ==========================
    // Angular Radius
    // ==========================

    const float angularRadius =
        radians(SUN_ANGULAR_RADIUS_DEG);

    const float diskRadius =
        2.0f * sin(angularRadius * 0.5f);

    // ==========================
    // Angular Distance
    // ==========================

    const float angularDistance =
        length(viewDirection - sunDirection);

    // ==========================
    // Anti-Aliasing
    // ==========================

    const float edgeWidth =
        max(
            fwidth(angularDistance) * 0.5f,
            0.000001f
        );

    const float sunCoverage =
        1.0f - smoothstep(
            diskRadius - edgeWidth,
            diskRadius + edgeWidth,
            angularDistance
        );

    // ==========================
    // Visibility
    // ==========================

    if (sunCoverage <= 0.0f ||
        hitGround)
    {
        return float3(0.0f, 0.0f, 0.0f);
    }

    // ==========================
    // Atmospheric Transmittance
    // ==========================

    const float cameraAltitude =
        GetCameraAltitudeKm();

    const float3 integratedDensity =
    IntegrateAtmosphereDensity(
        cameraAltitude,
        viewDirection.y,
        rayLengthKm,
        sampleCount
    );

    const float3 transmittance =
        GetTransmittance(
            integratedDensity
        );

    // ==========================
    // Final Sun Radiance
    // ==========================

    const float3 sunRadiance =
        transmittance
        * SUN_DISK_RADIANCE
        * sunCoverage;

    return max(sunRadiance, 0.0f);
}

// ==========================
// Reconstruct View Direction
// ==========================

float3 GetViewDirection(float2 uv)
{
    // UV -> NDC
    const float2 ndc = float2(
        uv.x * 2.0f - 1.0f,
        1.0f - uv.y * 2.0f
    );

    // Reconstruct a point inside the view frustum.
    const float4 clipPosition = float4(
        ndc.x,
        ndc.y,
        0.5f,
        1.0f
    );

    // Transform using rotation-only inverse view projection.
    const float4 worldDirection = mul(
        clipPosition,
        InverseViewProjection
    );

    return normalize(worldDirection.xyz);
}

#endif