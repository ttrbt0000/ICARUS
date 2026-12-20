#include "AtmosphereCommon.hlsli"

// ==========================
// Sky View LUT Resources
// ==========================

Texture2D<float4>
    SkyViewLUT : register(t8);

SamplerState
    SkyViewLUTSampler : register(s8);

// ==========================
// Aerial Perspective LUT Resources
// ==========================

Texture3D<float4>
    APScatteringLUT : register(t10);

Texture3D<float4>
    APTransmittanceLUT : register(t11);

SamplerState
    APLUTSampler : register(s10);

// ==========================
// Pixel Shader Input
// ==========================

struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

// ==========================
// Debug Settings
// ==========================

static const bool DEBUG_RAY_LENGTH = false;
static const bool DEBUG_DENSITY = false;
static const bool DEBUG_TRANSMITTANCE = false;
static const bool DEBUG_OZONE_TRANSMITTANCE = false;
static const bool DEBUG_TRANSMITTANCE_LUT = false;
static const bool DEBUG_SKY_VIEW_UV = false;
static const bool DEBUG_SKY_VIEW_LUT = false;

// 0 : Disabled
// 1 : LUT Coordinate Mapping
// 2 : Sphere Sample Directions
// 3 : Multi Scattering Ray Integration
// 4 : Multi Scattering LUT
// 5 : Multi Scattering LUT Validation

static const int DEBUG_MULTI_SCATTERING_MODE = 0;

// 0 : Disabled
// 1 : Transmittance / In-scattering
// 2 : Aerial Perspective Composition
// 3 : AP LUT Coordinate Mapping
// 4 : AP In-scattering LUT
// 5 : AP Transmittance LUT
// 6 : AP LUT Validation

static const int DEBUG_AERIAL_PERSPECTIVE_MODE = 0;

static const int DEBUG_AP_SLICE_INDEX = 31;

static const float DEBUG_AP_MAX_DISTANCE_KM = 10.0f;

static const int DEBUG_AP_SAMPLE_COUNT = 32;

static const float DEBUG_SAMPLE_DISTANCE_KM = 8.0f;

// ==========================
// Ray Marching Settings
// ==========================

static const int TRANSMITTANCE_SAMPLE_COUNT = 64;

static const int VIEW_SAMPLE_COUNT = 16;

static const int SUN_SAMPLE_COUNT = 8;

// ==========================
// Sample Sky View LUT
// ==========================

float3 SampleSkyViewLUT(
    float3 viewDirection,
    float altitudeKm
)
{
    // ==========================
    // View Direction -> LUT UV
    // ==========================

    const float2 uv =
        EncodeSkyViewLUTUV(
            viewDirection,
            altitudeKm
        );

    // ==========================
    // Sample Sky Radiance
    // ==========================

    const float3 skyRadiance =
        SkyViewLUT.SampleLevel(
            SkyViewLUTSampler,
            uv,
            0.0f
        ).rgb;

    return max(skyRadiance, 0.0f);
}

// ==========================
// Get Sky Radiance
// ==========================

float3 GetSkyRadiance(
    float3 skyViewDirection,
    float altitudeKm,
    float skyRayLengthKm
)
{
    // ==========================
    // Sky View LUT Path
    // ==========================

    [branch]
    if (SKY_VIEW_LUT_READY > 0.5f)
    {
        return SampleSkyViewLUT(
            skyViewDirection,
            altitudeKm
        );
    }

    // ==========================
    // Ray Marching Fallback
    // ==========================

    return ComputeSkyScattering(
        skyViewDirection,
        skyRayLengthKm,
        VIEW_SAMPLE_COUNT,
        SUN_SAMPLE_COUNT
    );
}

// ==========================
// Pixel Shader
// ==========================

float4 main(
    PSInput input
) : SV_TARGET0
{
    // ==========================
    // Debug : Transmittance LUT
    // ==========================

    if (DEBUG_TRANSMITTANCE_LUT)
    {
        if (TRANSMITTANCE_LUT_READY < 0.5f)
        {
        // LUT has not been generated.

            return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
        }

        const float3 lutColor =
        TransmittanceLUT.SampleLevel(
            TransmittanceLUTSampler,
            input.uv,
            0.0f
        ).rgb;

        return float4(
        lutColor,
        1.0f
    );
    }
    
    // ==========================
    // Debug : Sky View LUT
    // ==========================

    if (DEBUG_SKY_VIEW_LUT)
    {
        if (SKY_VIEW_LUT_READY < 0.5f)
        {
        // LUT has not been generated.

            return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
        }

        const float3 lutColor =
        SkyViewLUT.SampleLevel(
            SkyViewLUTSampler,
            input.uv,
            0.0f
        ).rgb;

        return float4(
        lutColor,
        1.0f
    );
    }
    
    // ==========================
    // Debug : Multi Scattering UV
    // ==========================

    if (DEBUG_MULTI_SCATTERING_MODE == 1)
    {
        const float atmosphereHeight =
        TOP_RADIUS_KM - BOTTOM_RADIUS_KM;

    // ==========================
    // Generate Test Parameters
    // ==========================

        const float expectedAltitude =
        input.uv.y * atmosphereHeight;

        const float expectedSunCosine =
        input.uv.x * 2.0f - 1.0f;

    // ==========================
    // Encode
    // ==========================

        const float2 lutUV =
        EncodeMultiScatteringLUTUV(
            expectedAltitude,
            expectedSunCosine
        );

    // ==========================
    // Decode
    // ==========================

        float decodedAltitude;
        float decodedSunCosine;

        DecodeMultiScatteringLUTUV(
        lutUV,
        decodedAltitude,
        decodedSunCosine
    );

    // ==========================
    // Round-trip Validation
    // ==========================

        const float altitudeError =
        abs(
            decodedAltitude -
            expectedAltitude
        );

        const float sunCosineError =
        abs(
            decodedSunCosine -
            expectedSunCosine
        );

        if (altitudeError > 0.001f ||
        sunCosineError > 0.0001f)
        {
            return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
        }

    // ==========================
    // Visualize Parameters
    // ==========================

        return float4(
        decodedSunCosine * 0.5f + 0.5f,
        decodedAltitude / atmosphereHeight,
        0.0f,
        1.0f
    );
    }
    
    // ==========================
    // Debug : Sphere Sampling
    // ==========================

    if (DEBUG_MULTI_SCATTERING_MODE == 2)
    {
        const int directionCount =
        max(
            (int) MULTI_SCATTERING_DIRECTION_COUNT,
            1
        );

    // ==========================
    // Debug Grid
    // ==========================

        const int gridSize =
        (int) ceil(
            sqrt((float) directionCount)
        );

        const int2 cell =
        min(
            (int2) (input.uv * gridSize),
            int2(gridSize - 1, gridSize - 1)
        );

        const int sampleIndex =
        cell.y * gridSize + cell.x;

        if (sampleIndex >= directionCount)
        {
            return float4(
            0.0f,
            0.0f,
            0.0f,
            1.0f
        );
        }

    // ==========================
    // Generate Direction
    // ==========================

        const float3 direction =
        GetSphereSampleDirection(
            sampleIndex,
            directionCount
        );

    // ==========================
    // Validate Unit Vector
    // ==========================

        const float directionError =
        abs(
            length(direction) - 1.0f
        );

        if (directionError > 0.0001f)
        {
            return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
        }

    // ==========================
    // Direction -> RGB
    // ==========================

        return float4(
        direction * 0.5f + 0.5f,
        1.0f
    );
    }
    
    // ==========================
    // Debug : Multi Scattering Ray
    // ==========================

    if (DEBUG_MULTI_SCATTERING_MODE == 3)
    {
        const float atmosphereHeight =
        TOP_RADIUS_KM - BOTTOM_RADIUS_KM;

    // ==========================
    // Split Debug Screen
    // ==========================

        const bool showFactor =
        input.uv.x >= 0.5f;

        const float u =
        showFactor
            ? input.uv.x * 2.0f - 1.0f
            : input.uv.x * 2.0f;

        const float altitudeKm =
        input.uv.y * atmosphereHeight;

        const float sunZenithCosine =
        u * 2.0f - 1.0f;

    // ==========================
    // Debug Ray Direction
    // ==========================

        const float3 rayDirection =
        float3(0.0f, 1.0f, 0.0f);

        const float3 sunDirection =
        GetMultiScatteringSunDirection(
            sunZenithCosine
        );

        const int sampleCount =
        max(
            (int) MULTI_SCATTERING_SAMPLE_COUNT,
            1
        );

    // ==========================
    // Integrate One Ray
    // ==========================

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

    // ==========================
    // Validate Results
    // ==========================

        if (!all(isfinite(scatteredRadiance)) ||
        !all(isfinite(scatteringFactor)) ||
        any(scatteredRadiance < 0.0f) ||
        any(scatteringFactor < 0.0f) ||
        any(scatteringFactor > 1.001f))
        {
            return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
        }

    // ==========================
    // Debug Output
    // ==========================

        const float3 debugColor =
        showFactor
            ? scatteringFactor
            : scatteredRadiance * 8.0f;

        return float4(
        debugColor,
        1.0f
    );
    }
    
    // ==========================
    // Debug : Multi Scattering LUT
    // ==========================

    if (DEBUG_MULTI_SCATTERING_MODE == 4 ||
    DEBUG_MULTI_SCATTERING_MODE == 5)
    {
    // ==========================
    // Check LUT Ready
    // ==========================

        if (MULTI_SCATTERING_LUT_READY < 0.5f)
        {
            return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
        }

    // ==========================
    // Exact Texel Coordinates
    // ==========================

        const int2 lutSize = int2(
        MULTI_SCATTERING_LUT_WIDTH,
        MULTI_SCATTERING_LUT_HEIGHT
    );

        const int2 texelPosition =
        clamp(
            (int2) (input.uv * (float2) lutSize),
            int2(0, 0),
            lutSize - int2(1, 1)
        );

        const float4 texelValue =
        MultiScatteringLUT.Load(
            int3(texelPosition, 0)
        );

    // ==========================
    // Validate Texel
    // ==========================

        const bool valid =
        all(isfinite(texelValue)) &&
        texelValue.a > 0.5f &&
        all(texelValue.rgb >= 0.0f);

        if (!valid)
        {
            return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
        }

    // ==========================
    // Mode 5 : Validity
    // ==========================

        if (DEBUG_MULTI_SCATTERING_MODE == 5)
        {
            return float4(
            0.0f,
            1.0f,
            0.0f,
            1.0f
        );
        }

    // ==========================
    // Mode 4 : Scattering Value
    // ==========================

        const float3 psiMS =
        MultiScatteringLUT.SampleLevel(
            MultiScatteringLUTSampler,
            input.uv,
            0.0f
        ).rgb;

        const float DEBUG_GAIN = 16.0f;

        return float4(
        max(psiMS, 0.0f) * DEBUG_GAIN,
        1.0f
    );
    }
    
    // ==========================
    // Debug : Aerial Perspective
    // ==========================

    if (DEBUG_AERIAL_PERSPECTIVE_MODE == 1 ||
    DEBUG_AERIAL_PERSPECTIVE_MODE == 2)
    {
    // ==========================
    // Split Screen
    // ==========================

        const bool rightSide =
        input.uv.x >= 0.5f;

        const float u =
        rightSide
            ? input.uv.x * 2.0f - 1.0f
            : input.uv.x * 2.0f;

    // ==========================
    // Test Distance
    // ==========================

        const float distanceKm =
        u * DEBUG_AP_MAX_DISTANCE_KM;

    // ==========================
    // Horizontal View Direction
    // ==========================

        float2 sunForward;
        float2 sunSide;

        GetSkyViewBasis(
        sunForward,
        sunSide
    );

        const float3 testDirection =
        float3(
            sunForward.x,
            0.0f,
            sunForward.y
        );

    // ==========================
    // Compute Aerial Perspective
    // ==========================

        const AerialPerspectiveResult atmosphere =
        ComputeAerialPerspective(
            testDirection,
            distanceKm,
            DEBUG_AP_SAMPLE_COUNT,
            SUN_SAMPLE_COUNT
        );

    // ==========================
    // Validate Result
    // ==========================

        if (!all(isfinite(atmosphere.inScattering)) ||
        !all(isfinite(atmosphere.transmittance)) ||
        any(atmosphere.inScattering < 0.0f) ||
        any(atmosphere.transmittance < 0.0f) ||
        any(atmosphere.transmittance > 1.0f))
        {
            return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
        }

    // ==========================
    // Mode 1
    // ==========================

        if (DEBUG_AERIAL_PERSPECTIVE_MODE == 1)
        {
            const float3 debugColor =
            rightSide
                ? atmosphere.inScattering
                : atmosphere.transmittance;

            return float4(
            debugColor,
            1.0f
        );
        }

    // ==========================
    // Mode 2
    // ==========================

        const float3 objectColor =
        float3(
            0.45f,
            0.20f,
            0.08f
        );

        const float3 finalColor =
        rightSide
            ? ApplyAerialPerspective(
                objectColor,
                atmosphere
            )
            : objectColor;

        return float4(
        finalColor,
        1.0f
    );
    }
    
    // ==========================
    // Debug : AP LUT Coordinates
    // ==========================

    if (DEBUG_AERIAL_PERSPECTIVE_MODE == 3)
    {
        const bool rightSide =
        input.uv.x >= 0.5f;

        const float u =
        rightSide
            ? input.uv.x * 2.0f - 1.0f
            : input.uv.x * 2.0f;

    // ==========================
    // Test Parameters
    // ==========================

        const float maxDistance =
        max(AP_MAX_DISTANCE_KM, 0.000001f);

        const float expectedDistance =
        u * maxDistance;

        const float2 expectedScreenUV =
        input.uv;

    // ==========================
    // Encode
    // ==========================

        const float3 uvw =
        EncodeAerialPerspectiveLUTUVW(
            expectedScreenUV,
            expectedDistance
        );

    // ==========================
    // Decode
    // ==========================

        float2 decodedScreenUV;
        float decodedDistance;

        DecodeAerialPerspectiveLUTUVW(
        uvw,
        decodedScreenUV,
        decodedDistance
    );

    // ==========================
    // Round-trip Validation
    // ==========================

        const float distanceError =
        abs(
            decodedDistance -
            expectedDistance
        );

        const float screenUVError =
        length(
            decodedScreenUV -
            expectedScreenUV
        );

        if (!all(isfinite(uvw)) ||
        !isfinite(decodedDistance) ||
        distanceError > 0.001f ||
        screenUVError > 0.0001f)
        {
            return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
        }

    // ==========================
    // Slice Visualization
    // ==========================

        const float depth =
        max(AP_LUT_DEPTH, 2.0f);

        const float normalizedW =
        TexelUVToUnit(
            uvw.z,
            depth
        );

        const float sliceCoordinate =
        rightSide
            ? normalizedW
            : u;

        const float sliceIndex =
        floor(
            sliceCoordinate *
            (depth - 1.0f)
        );

        const float stripe =
        fmod(sliceIndex, 2.0f);

    // ==========================
    // Debug Output
    // ==========================

        const float3 debugColor =
        rightSide
            ? lerp(
                float3(0.02f, 0.08f, 0.25f),
                float3(0.15f, 0.50f, 1.00f),
                stripe
            )
            : lerp(
                float3(0.05f, 0.05f, 0.05f),
                float3(0.80f, 0.80f, 0.80f),
                stripe
            );

        return float4(
        debugColor,
        1.0f
    );
    }
    
    // ==========================
// Debug : AP LUT Slice
// ==========================

    if (DEBUG_AERIAL_PERSPECTIVE_MODE == 4 ||
    DEBUG_AERIAL_PERSPECTIVE_MODE == 5)
    {
        if (AP_LUT_READY < 0.5f)
        {
            return float4(
            1.0f, 0.0f, 1.0f, 1.0f
        );
        }

    // ==========================
    // Select Slice
    // ==========================

        const int depth =
        max((int) AP_LUT_DEPTH, 1);

        const int sliceIndex =
        clamp(
            DEBUG_AP_SLICE_INDEX,
            0,
            depth - 1
        );

    // ==========================
    // Voxel Center Coordinate
    // ==========================

        const float w =
        ((float) sliceIndex + 0.5f) /
        (float) depth;

        const float3 uvw =
        float3(input.uv, w);

    // ==========================
    // Sample AP LUT
    // ==========================

        float4 lutValue;

        if (DEBUG_AERIAL_PERSPECTIVE_MODE == 4)
        {
            lutValue =
            APScatteringLUT.SampleLevel(
                APLUTSampler,
                uvw,
                0.0f
            );
        }
        else
        {
            lutValue =
            APTransmittanceLUT.SampleLevel(
                APLUTSampler,
                uvw,
                0.0f
            );
        }

    // ==========================
    // Validate Result
    // ==========================

        if (!all(isfinite(lutValue)) ||
        lutValue.a < 0.999f ||
        any(lutValue.rgb < 0.0f))
        {
            return float4(
            1.0f, 0.0f, 1.0f, 1.0f
        );
        }

        return float4(
        lutValue.rgb,
        1.0f
    );
    }
    
    // ==========================
// Debug : AP LUT Validation
// ==========================

    if (DEBUG_AERIAL_PERSPECTIVE_MODE == 6)
    {
        if (AP_LUT_READY < 0.5f)
        {
            return float4(
            1.0f, 0.0f, 1.0f, 1.0f
        );
        }

    // ==========================
    // Exact Voxel Coordinates
    // ==========================

        const int2 lutSize =
        int2(
            AP_LUT_WIDTH,
            AP_LUT_HEIGHT
        );

        const int2 texelPosition =
        clamp(
            (int2) (input.uv * (float2) lutSize),
            int2(0, 0),
            lutSize - int2(1, 1)
        );

        const int depth =
        max((int) AP_LUT_DEPTH, 1);

    // ==========================
    // Validate All Slices
    // ==========================

    [loop]
        for (int slice = 0; slice < depth; ++slice)
        {
            const int4 voxelPosition =
            int4(
                texelPosition,
                slice,
                0
            );

            const float4 scattering =
            APScatteringLUT.Load(
                voxelPosition
            );

            const float4 transmittance =
            APTransmittanceLUT.Load(
                voxelPosition
            );

            const bool valid =
            all(isfinite(scattering)) &&
            all(isfinite(transmittance)) &&
            scattering.a > 0.5f &&
            transmittance.a > 0.5f &&
            all(scattering.rgb >= 0.0f) &&
            all(transmittance.rgb >= 0.0f) &&
            all(transmittance.rgb <= 1.0f);

            if (!valid)
            {
                return float4(
                1.0f, 0.0f, 1.0f, 1.0f
            );
            }

        // ==========================
        // Validate Zero-distance Slice
        // ==========================

            if (slice == 0)
            {
                const bool zeroDistanceValid =
                all(abs(scattering.rgb) < 0.0001f) &&
                all(abs(
                    transmittance.rgb - 1.0f
                ) < 0.0001f);

                if (!zeroDistanceValid)
                {
                    return float4(
                    1.0f, 0.0f, 1.0f, 1.0f
                );
                }
            }
        }

    // All slices are valid.

        return float4(
        0.0f, 1.0f, 0.0f, 1.0f
    );
    }
    
    // ==========================
    // World Space View Direction
    // ==========================

    float3 viewDirection =
        GetViewDirection(input.uv);

    // ==========================
    // Atmosphere Ray
    // ==========================

    const float cameraAltitude =
    GetCameraAltitudeKm();

    bool hitGround = false;

    // ==========================
    // Actual View Ray
    // ==========================

    const float rayLength =
    GetAtmosphereRayLength(
        viewDirection,
        hitGround
    );

    // ==========================
    // Sky Background Direction
    // ==========================

    const float3 skyViewDirection =
    GetSkyBackgroundDirection(
        viewDirection,
        cameraAltitude
    );

    // ==========================
    // Sky Background Ray Length
    // ==========================

    const float skyRayLength =
    GetAtmosphereTopRayLengthFrom(
        cameraAltitude,
        skyViewDirection.y
    );
    
    // ==========================
    // Debug : Sky View LUT UV
    // ==========================

    if (DEBUG_SKY_VIEW_UV)
    {
    // ==========================
    // Encode View Direction
    // ==========================

        const float2 skyUV =
        EncodeSkyViewLUTUV(
            skyViewDirection,
            cameraAltitude
        );

    // ==========================
    // Decode View Direction
    // ==========================

        const float3 decodedDirection =
        DecodeSkyViewLUTUV(
            skyUV,
            cameraAltitude
        );

    // ==========================
    // Mirror Original Direction
    // ==========================

        float2 sunForward;
        float2 sunSide;

        GetSkyViewBasis(
        sunForward,
        sunSide
    );

        float3 expectedDirection =
        skyViewDirection;

        const float sideComponent =
        dot(
            expectedDirection.xz,
            sunSide
        );

        if (sideComponent < 0.0f)
        {
            expectedDirection.xz -=
            2.0f
            * sideComponent
            * sunSide;
        }

    // ==========================
    // Round-trip Error
    // ==========================

        const float directionError =
        length(
            expectedDirection
            - decodedDirection
        );

    // Magenta indicates a mapping error.

        if (directionError > 0.0001f)
        {
            return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
        }

    // ==========================
    // Visualize Unit Coordinates
    // ==========================

        const float u =
        TexelUVToUnit(
            skyUV.x,
            SKY_VIEW_LUT_WIDTH
        );

        const float v =
        TexelUVToUnit(
            skyUV.y,
            SKY_VIEW_LUT_HEIGHT
        );

        return float4(
        u,
        v,
        0.0f,
        1.0f
    );
    }

    // ==========================
    // Debug : Ray Length
    // ==========================

    if (DEBUG_RAY_LENGTH)
    {
        if (hitGround)
        {
            return float4(
                1.0f, 0.0f, 0.0f, 1.0f
            );
        }

        float factor =
            saturate(rayLength / 900.0f);

        float3 debugColor = lerp(
            float3(0.0f, 0.05f, 0.15f),
            float3(0.0f, 1.0f, 1.0f),
            factor
        );

        return float4(debugColor, 1.0f);
    }

    // ==========================
    // Debug : Density
    // ==========================

    if (DEBUG_DENSITY)
    {
        const float cameraAltitude =
            GetCameraAltitudeKm();

        const float sampleDistance = min(
            DEBUG_SAMPLE_DISTANCE_KM,
            rayLength
        );

        const float sampleAltitude =
            GetAltitudeAlongRayKm(
                cameraAltitude,
                viewDirection.y,
                sampleDistance
            );

        const float3 density =
            GetAtmosphereDensity(sampleAltitude);

        const float3 debugColor = float3(
            0.0f,
            density.y,
            density.x
        );

        return float4(debugColor, 1.0f);
    }
    
    // ==========================
    // Debug : Transmittance
    // ==========================

    if (DEBUG_TRANSMITTANCE)
    {
        const float cameraAltitude =
        GetCameraAltitudeKm();

        const float3 integratedDensity =
            IntegrateAtmosphereDensity(
                cameraAltitude,
                viewDirection.y,
                rayLength,
                TRANSMITTANCE_SAMPLE_COUNT
            );

        const float3 transmittance =
        GetTransmittance(
            integratedDensity
        );

        return float4(
        transmittance,
        1.0f
    );
    }
    
    // ==========================
    // Debug : Ozone Transmittance
    // ==========================

    if (DEBUG_OZONE_TRANSMITTANCE)
    {
        const float3 integratedDensity =
        IntegrateAtmosphereDensity(
            GetCameraAltitudeKm(),
            viewDirection.y,
            rayLength,
            TRANSMITTANCE_SAMPLE_COUNT
        );

        const float3 ozoneOpticalDepth =
        OZONE_ABSORPTION
        * integratedDensity.z
        * OZONE_STRENGTH;

        const float3 ozoneTransmittance =
        exp(-ozoneOpticalDepth);

        return float4(
        ozoneTransmittance,
        1.0f
    );
    }

    // ==========================
    // Sky Radiance
    // ==========================
    
        const float3 skyColor =
        GetSkyRadiance(
            skyViewDirection,
            cameraAltitude,
            skyRayLength
        );
    
    // ==========================
    // Sun Disk
    // ==========================
    
        const float3 sunColor =
        ComputeSunDisk(
            viewDirection,
            rayLength,
            hitGround,
            TRANSMITTANCE_SAMPLE_COUNT
        );
    
    // ==========================
    // Final Sky Color
    // ==========================
    
        const float3 finalColor =
        skyColor + sunColor;
    
        return float4(
        finalColor,
        1.0f
    );
}