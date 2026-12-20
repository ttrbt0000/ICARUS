#include "../Atmosphere/SkyViewMapping.hlsli"

Texture2D modelTexture : register(t0);
Texture2D terrainRockTexture : register(t1);
Texture2D terrainGroundTexture : register(t2);

// Shadow Map
Texture2DArray<float> shadowMap : register(t3);

SamplerState modelSampler : register(s0);

SamplerComparisonState shadowSampler : register(s1);

// ==========================
// Sky View LUT Resources
// ==========================

Texture2D<float4>
    SkyViewSceneLUT : register(t8);

SamplerState
    SkyViewSceneSampler : register(s8);

// ==========================
// Aerial Perspective LUT Resources
// ==========================

Texture3D<float4>
    APScatteringLUT : register(t10);

Texture3D<float4>
    APTransmittanceLUT : register(t11);

SamplerState
    APLUTSampler : register(s10);

cbuffer MaterialBuffer : register(b1)
{
    float4 diffuseColor;

    int useTexture;
    int useLighting;
    float hitBrightness;
    float metallic;

    float roughness;
    int terrainMode;

    int useTerrainRockTexture;
    float terrainRockScale;
    
    float4 terrainGroundColor;
    float4 terrainRockColor;
    
    // Terrain Ground Texture
    int useTerrainGroundTexture;
    float terrainGroundScale;
    float2 terrainPadding;
};


cbuffer LightBuffer : register(b2)
{
    float3 lightDirection;
    float lightIntensity;

    float3 lightColor;
    float ambientStrength;
};

cbuffer CameraBuffer : register(b3)
{
    float3 cameraPosition;
    float aerialPerspectiveStrength;

    // x : Viewport TopLeftX
    // y : Viewport TopLeftY
    // z : Viewport Width
    // w : Viewport Height
    float4 aerialPerspectiveViewport;

    // x : World Unit (km)
    // y : Maximum Distance (km)
    // z : LUT Depth
    // w : LUT Ready
    float4 aerialPerspectiveParameters;
    
    // xyz : Sun Direction
    // w   : Sky View LUT Ready
    float4 skyViewSceneParameters;
    
    float4 skyViewMappingParameters;
};

// ==========================
// Aerial Perspective Parameters
// ==========================

#define AP_WORLD_UNIT_KM \
    aerialPerspectiveParameters.x

#define AP_MAX_DISTANCE_KM \
    aerialPerspectiveParameters.y

#define AP_LUT_DEPTH \
    aerialPerspectiveParameters.z

#define AP_LUT_READY \
    aerialPerspectiveParameters.w

#define AP_STRENGTH \
    aerialPerspectiveStrength

#define SCENE_SUN_DIRECTION \
    skyViewSceneParameters.xyz

#define SCENE_SKY_VIEW_READY \
    skyViewSceneParameters.w

#define SCENE_REFERENCE_LEVEL \
    skyViewMappingParameters.x

#define SCENE_BOTTOM_RADIUS_KM \
    skyViewMappingParameters.y

#define SCENE_SKY_VIEW_LUT_WIDTH \
    skyViewMappingParameters.z

#define SCENE_SKY_VIEW_LUT_HEIGHT \
    skyViewMappingParameters.w

cbuffer TerrainMotionBuffer : register(b4)
{
    matrix currentViewProjection;
    matrix previousViewProjection;

    int terrainMotionDebugEnabled;
    float3 terrainMotionPadding;
};

cbuffer ShadowBuffer : register(b5)
{
    matrix lightViewProjection[3];

    float4 cascadeFarDepths;
    float4 cascadeNormalBiases;
    float4 cascadeBlendStarts;

    float receiverBias;
    int shadowEnabled;
    int cascadeCount;
    int shadowDebugMode;

    // Shadow Distance Fade
    float distanceFadeStart;
    float distanceFadeEnd;
    float2 shadowPadding;

    // Bias Multipliers
    float MODEL_NORMAL_BIAS_MULTIPLIER;
    float MODEL_RECEIVER_BIAS_MULTIPLIER;
    float TERRAIN_NORMAL_BIAS_MULTIPLIER;
    float TERRAIN_RECEIVER_BIAS_MULTIPLIER;

    // PCF Radius
    float MODEL_PCF_RADIUS;
    float3 TERRAIN_PCF_RADII;
};

struct PS_INPUT
{
    float4 position : SV_POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float3 worldPosition : TEXCOORD1;

    float viewZ : TEXCOORD2;
};

struct PS_OUTPUT
{
    float4 color : SV_TARGET0;
    float4 motion : SV_TARGET1;
};

// ==========================
// Aerial Perspective Debug
// ==========================

// 0 : Disabled
// 1 : Screen UV
// 2 : LUT Depth Coordinate
// 3 : In-scattering
// 4 : Transmittance
// 5 : LUT Validation
// 6 : Raw Sky View LUT
// 7 : Directional Sky Radiance

static const int DEBUG_TERRAIN_AP_MODE = 0;

// ==========================
// Terrain Horizon Blend
// ==========================

static const bool ENABLE_TERRAIN_HORIZON_BLEND = true;

static const bool USE_SKY_VIEW_HORIZON_COLOR = true;

static const float TERRAIN_HORIZON_BLEND_START = 0.15f;

static const float TERRAIN_HORIZON_BLEND_STRENGTH = 1.0f;

// ==========================
// Model Aerial Perspective
// ==========================

static const bool ENABLE_MODEL_AERIAL_PERSPECTIVE = true;

// 0 : Normal Rendering
// 1 : In-scattering
// 2 : Transmittance Loss (Amplified)
// 3 : LUT Validation

static const int DEBUG_MODEL_AP_MODE = 0;

// ==========================
// Atmosphere Lighting
// ==========================

static const bool ENABLE_SKY_AMBIENT_LIGHT = true;

static const float SKY_AMBIENT_LIGHT_STRENGTH = 0.65f;

// =========================
// Terrain Lighting Settings
// =========================

static const float TERRAIN_AMBIENT_STRENGTH = 0.12f;
static const float TERRAIN_DIRECT_STRENGTH = 0.95f;
static const float TERRAIN_DIFFUSE_POWER = 1.4f;

// =========================
// Terrain Anti-Tiling
// =========================

static const bool ENABLE_TERRAIN_ANTI_TILING = true;

static const float TERRAIN_SECONDARY_SCALE = 0.73f;
static const float TERRAIN_ANTI_TILING_NOISE_SCALE = 0.35f;

// =========================
// Terrain Macro Color Variation
// =========================

static const bool ENABLE_TERRAIN_MACRO_COLOR = true;

static const float TERRAIN_MACRO_COLOR_SCALE = 0.003f;
static const float TERRAIN_MACRO_COLOR_STRENGTH = 1.0f;

// 暗い赤褐色寄り
static const float3 TERRAIN_MACRO_DARK_TINT =
    float3(0.82f, 0.70f, 0.68f);

// 明るい砂岩寄り
static const float3 TERRAIN_MACRO_LIGHT_TINT =
    float3(1.18f, 1.30f, 1.32f);

// =========================
// Terrain Near Surface Detail
// =========================

static const bool ENABLE_TERRAIN_NEAR_DETAIL = true;

static const float TERRAIN_NEAR_DETAIL_SCALE = 0.25f;

static const float TERRAIN_NEAR_DETAIL_STRENGTH = 0.5f;

static const float TERRAIN_NEAR_DETAIL_FADE_START = 100.0f;

static const float TERRAIN_NEAR_DETAIL_FADE_END = 400.0f;

static const bool DEBUG_TERRAIN_MATERIAL_BLEND = false;

// ==========================
// Get Aerial Perspective Screen UV
// ==========================

float2 GetAerialPerspectiveScreenUV(
    float2 pixelPosition
)
{
    const float2 viewportOrigin =
        aerialPerspectiveViewport.xy;

    const float2 viewportSize =
        max(
            aerialPerspectiveViewport.zw,
            float2(1.0f, 1.0f)
        );

    return
        (pixelPosition - viewportOrigin)
        / viewportSize;
}

// ==========================
// Get Aerial Perspective Depth UV
// ==========================

float GetAerialPerspectiveDepthUV(
    float cameraDistance
)
{
    // World Units -> Kilometers

    const float distanceKm =
        max(cameraDistance, 0.0f)
        * AP_WORLD_UNIT_KM;

    const float maxDistanceKm =
        max(
            AP_MAX_DISTANCE_KM,
            0.000001f
        );

    // Non-linear Distance Mapping

    const float normalizedDistance =
        saturate(
            distanceKm / maxDistanceKm
        );

    const float normalizedW =
        sqrt(normalizedDistance);

    // Texel Center Correction

    const float depth =
        max(AP_LUT_DEPTH, 2.0f);

    return
        (
            0.5f +
            normalizedW * (depth - 1.0f)
        )
        / depth;
}

// ==========================
// Get Aerial Perspective LUT UVW
// ==========================

float3 GetAerialPerspectiveLUTUVW(
    float2 pixelPosition,
    float cameraDistance
)
{
    const float2 screenUV =
        GetAerialPerspectiveScreenUV(
            pixelPosition
        );

    const float depthUV =
        GetAerialPerspectiveDepthUV(
            cameraDistance
        );

    return float3(
        saturate(screenUV),
        depthUV
    );
}

// ==========================
// Scene Camera Altitude
// ==========================

float GetSceneCameraAltitudeKm()
{
    const float altitude =
        (cameraPosition.y -
         SCENE_REFERENCE_LEVEL)
        * AP_WORLD_UNIT_KM;

    return max(
        altitude,
        0.0f
    );
}

// ==========================
// Sample Scene Sky View LUT
// ==========================

bool TrySampleSceneSkyViewLUT(
    float3 worldPosition,
    out float3 skyColor
)
{
    skyColor =
        float3(0.0f, 0.0f, 0.0f);

    // ==========================
    // Validate Parameters
    // ==========================

    [branch]
    if (SCENE_SKY_VIEW_READY < 0.5f)
    {
        return false;
    }

    if (!all(isfinite(skyViewMappingParameters)) ||
        !all(isfinite(SCENE_SUN_DIRECTION)) ||
        SCENE_BOTTOM_RADIUS_KM <= 0.0f ||
        SCENE_SKY_VIEW_LUT_WIDTH < 2.0f ||
        SCENE_SKY_VIEW_LUT_HEIGHT < 2.0f ||
        AP_WORLD_UNIT_KM <= 0.0f)
    {
        return false;
    }

    // ==========================
    // World Space View Direction
    // ==========================

    const float3 direction =
        worldPosition - cameraPosition;

    const float directionLengthSq =
        dot(direction, direction);

    if (!isfinite(directionLengthSq) ||
        directionLengthSq <= 0.00000001f)
    {
        return false;
    }

    const float3 viewDirection =
        direction *
        rsqrt(directionLengthSq);

    // ==========================
    // Sun Direction
    // ==========================

    const float sunLengthSq =
        dot(
            SCENE_SUN_DIRECTION,
            SCENE_SUN_DIRECTION
        );

    if (!isfinite(sunLengthSq) ||
        sunLengthSq <= 0.00000001f)
    {
        return false;
    }

    const float3 sunDirection =
        SCENE_SUN_DIRECTION *
        rsqrt(sunLengthSq);

    // ==========================
    // Encode Sky View LUT UV
    // ==========================

    const float2 skyUV =
        SkyMappingEncodeUV(
            viewDirection,

            GetSceneCameraAltitudeKm(),

            SCENE_BOTTOM_RADIUS_KM,

            sunDirection,

            float2(
                SCENE_SKY_VIEW_LUT_WIDTH,
                SCENE_SKY_VIEW_LUT_HEIGHT
            )
        );

    if (!all(isfinite(skyUV)) ||
        any(skyUV < 0.0f) ||
        any(skyUV > 1.0f))
    {
        return false;
    }

    // ==========================
    // Sample Sky Radiance
    // ==========================

    const float3 skyValue =
        SkyViewSceneLUT.SampleLevel(
            SkyViewSceneSampler,
            skyUV,
            0.0f
        ).rgb;

    // ==========================
    // Validate Result
    // ==========================

    if (!all(isfinite(skyValue)) ||
        any(skyValue < 0.0f))
    {
        return false;
    }

    skyColor = skyValue;

    return true;
}

// ==========================
// Scene Sky Ambient Color
// ==========================

float3 GetSceneSkyAmbientColor(
    float3 fallbackColor
)
{
    if (!ENABLE_SKY_AMBIENT_LIGHT)
    {
        return fallbackColor;
    }

    // Sample the sky at zenith.

    const float3 samplePosition =
        cameraPosition +
        float3(0.0f, 100.0f, 0.0f);

    float3 skyColor;

    const bool validSky =
        TrySampleSceneSkyViewLUT(
            samplePosition,
            skyColor
        );

    if (!validSky)
    {
        return fallbackColor;
    }

    const float maxChannel =
        max(
            skyColor.r,
            max(skyColor.g, skyColor.b)
        );

    if (maxChannel <= 0.000001f)
    {
        return fallbackColor;
    }

    // Preserve the artistic ambient intensity.
    // Use the atmosphere primarily for its color.

    const float3 skyTint =
        skyColor / maxChannel;

    return lerp(
        fallbackColor,
        skyTint,
        saturate(SKY_AMBIENT_LIGHT_STRENGTH)
    );
}

// ==========================
// Sample Aerial Perspective LUT
// ==========================

bool TrySampleAerialPerspectiveLUT(
    float3 uvw,
    out float3 inScattering,
    out float3 transmittance
)
{
    // ==========================
    // Default Values
    // ==========================

    inScattering =
        float3(0.0f, 0.0f, 0.0f);

    transmittance =
        float3(1.0f, 1.0f, 1.0f);

    // ==========================
    // Check LUT Availability
    // ==========================

    [branch]
    if (AP_LUT_READY < 0.5f)
    {
        return false;
    }

    // ==========================
    // Validate Coordinates
    // ==========================

    if (!all(isfinite(uvw)) ||
        any(uvw < 0.0f) ||
        any(uvw > 1.0f))
    {
        return false;
    }

    // ==========================
    // Sample In-scattering
    // ==========================

    const float4 scatteringValue =
        APScatteringLUT.SampleLevel(
            APLUTSampler,
            uvw,
            0.0f
        );

    // ==========================
    // Sample Transmittance
    // ==========================

    const float4 transmittanceValue =
        APTransmittanceLUT.SampleLevel(
            APLUTSampler,
            uvw,
            0.0f
        );

    // ==========================
    // Validate LUT Values
    // ==========================

    const bool valid =
        all(isfinite(scatteringValue)) &&
        all(isfinite(transmittanceValue)) &&
        scatteringValue.a >= 0.999f &&
        transmittanceValue.a >= 0.999f &&
        all(scatteringValue.rgb >= 0.0f) &&
        all(transmittanceValue.rgb >= 0.0f) &&
        all(transmittanceValue.rgb <= 1.0f);

    if (!valid)
    {
        return false;
    }

    // ==========================
    // Output Results
    // ==========================

    inScattering =
        scatteringValue.rgb;

    transmittance =
        transmittanceValue.rgb;

    return true;
}


// ==========================
// Apply Aerial Perspective
// ==========================

float3 ApplyAerialPerspective(
    float3 objectColor,
    float3 inScattering,
    float3 transmittance
)
{
    // ==========================
    // Atmospheric Composition
    // ==========================

    const float3 aerialColor =
        objectColor * transmittance
        + inScattering;

    // ==========================
    // Aerial Perspective Strength
    // ==========================

    const float strength =
        saturate(AP_STRENGTH);

    return lerp(
        objectColor,
        aerialColor,
        strength
    );
}

// ==========================
// Apply Terrain Horizon Blend
// ==========================

float3 ApplyTerrainHorizonBlend(
    float3 aerialColor,
    float3 fogColor,
    float fogFactor,
    float3 worldPosition
)
{
    if (!ENABLE_TERRAIN_HORIZON_BLEND)
    {
        return aerialColor;
    }

    // ==========================
    // Far Distance Blend Factor
    // ==========================

    const float horizonFactor =
        smoothstep(
            TERRAIN_HORIZON_BLEND_START,
            1.0f,
            saturate(fogFactor)
        );

    const float blendStrength =
        horizonFactor *
        saturate(
            TERRAIN_HORIZON_BLEND_STRENGTH
        );

    // ==========================
    // Skip Unnecessary Sampling
    // ==========================

    [branch]
    if (blendStrength <= 0.0f)
    {
        return aerialColor;
    }

    // ==========================
    // Default Horizon Color
    // ==========================

    float3 horizonColor = fogColor;

    // ==========================
    // Sample Sky View LUT
    // ==========================

    if (USE_SKY_VIEW_HORIZON_COLOR)
    {
        float3 skyColor;

        const bool validSky =
            TrySampleSceneSkyViewLUT(
                worldPosition,
                skyColor
            );

        if (validSky)
        {
            horizonColor = skyColor;
        }
    }

    // ==========================
    // Horizon Composition
    // ==========================

    return lerp(
        aerialColor,
        horizonColor,
        blendStrength
    );
}

// ==========================
// Apply Terrain Atmosphere
// ==========================

float3 ApplyTerrainAtmosphere(
    float3 litTerrainColor,
    float3 worldPosition,
    float2 pixelPosition,
    float cameraDistance,
    float3 fogColor,
    float fogFactor
)
{
    // ==========================
    // Aerial Perspective Toggle
    // ==========================

    [branch]
    if (AP_STRENGTH <= 0.0f)
    {
        return litTerrainColor;
    }

    // ==========================
    // Aerial Perspective
    // ==========================

    [branch]
    if (AP_LUT_READY > 0.5f)
    {
        const float3 apUVW =
            GetAerialPerspectiveLUTUVW(
                pixelPosition,
                cameraDistance
            );

        float3 inScattering;
        float3 transmittance;

        const bool validLUT =
            TrySampleAerialPerspectiveLUT(
                apUVW,
                inScattering,
                transmittance
            );

        if (validLUT)
        {
            // Physical Aerial Perspective

            const float3 aerialColor =
                ApplyAerialPerspective(
                    litTerrainColor,
                    inScattering,
                    transmittance
                );

            // Terrain Horizon Blend

            return ApplyTerrainHorizonBlend(
                aerialColor,
                fogColor,
                fogFactor,
                worldPosition
            );
        }
    }

    // ==========================
    // Legacy Fog Fallback
    // ==========================

    return lerp(
        litTerrainColor,
        fogColor,
        fogFactor
    );
}

// ==========================
// Apply Model Atmosphere
// ==========================

float4 ApplyModelAtmosphere(
    float4 objectColor,
    float3 worldPosition,
    float2 pixelPosition
)
{
    // ==========================
    // Aerial Perspective Toggle
    // ==========================

    [branch]
    if (AP_STRENGTH <= 0.0f)
    {
        return objectColor;
    }

    // ==========================
    // Check Rendering Mode
    // ==========================

    if (!ENABLE_MODEL_AERIAL_PERSPECTIVE &&
        DEBUG_MODEL_AP_MODE == 0)
    {
        return objectColor;
    }

    // ==========================
    // Check LUT Availability
    // ==========================

    [branch]
    if (AP_LUT_READY < 0.5f)
    {
        if (DEBUG_MODEL_AP_MODE != 0)
        {
            return float4(
                1.0f, 0.0f, 1.0f, objectColor.a
            );
        }

        return objectColor;
    }

    // ==========================
    // Camera Distance
    // ==========================

    const float cameraDistance =
        distance(
            cameraPosition,
            worldPosition
        );

    // ==========================
    // Compute LUT Coordinates
    // ==========================

    const float3 apUVW =
        GetAerialPerspectiveLUTUVW(
            pixelPosition,
            cameraDistance
        );

    // ==========================
    // Sample Aerial Perspective LUT
    // ==========================

    float3 inScattering;
    float3 transmittance;

    const bool validLUT =
        TrySampleAerialPerspectiveLUT(
            apUVW,
            inScattering,
            transmittance
        );

    if (!validLUT)
    {
        if (DEBUG_MODEL_AP_MODE != 0)
        {
            return float4(
                1.0f, 0.0f, 1.0f, objectColor.a
            );
        }

        return objectColor;
    }

    // ==========================
    // Debug : In-scattering
    // ==========================

    if (DEBUG_MODEL_AP_MODE == 1)
    {
        return float4(
            inScattering,
            objectColor.a
        );
    }

    // ==========================
    // Debug : Transmittance Loss
    // ==========================

    if (DEBUG_MODEL_AP_MODE == 2)
    {
        const float3 transmittanceLoss =
            saturate(
                (1.0f - transmittance) * 10.0f
            );

        return float4(
            transmittanceLoss,
            objectColor.a
        );
    }

    // ==========================
    // Debug : LUT Validation
    // ==========================

    if (DEBUG_MODEL_AP_MODE == 3)
    {
        return float4(
            0.0f, 1.0f, 0.0f, objectColor.a
        );
    }

    // ==========================
    // Physical Aerial Perspective
    // ==========================

    const float3 aerialColor =
        ApplyAerialPerspective(
            objectColor.rgb,
            inScattering,
            transmittance
        );

    return float4(
        aerialColor,
        objectColor.a
    );
}

// =========================
// Terrain Noise
// =========================

// 2D座標から疑似乱数を生成
float TerrainHash(float2 p)
{
    p = frac(p * float2(123.34f, 345.45f));
    p += dot(p, p + 34.345f);

    return frac(p.x * p.y);
}

// 滑らかな2Dノイズ
float TerrainNoise(float2 p)
{
    float2 cell = floor(p);
    float2 local = frac(p);

    local = local * local
        * (3.0f - 2.0f * local);

    float a = TerrainHash(cell);
    float b = TerrainHash(cell + float2(1.0f, 0.0f));
    float c = TerrainHash(cell + float2(0.0f, 1.0f));
    float d = TerrainHash(cell + float2(1.0f, 1.0f));

    float bottom = lerp(a, b, local.x);
    float top = lerp(c, d, local.x);

    return lerp(bottom, top, local.y);
}

float3 SampleTerrainAntiTiling(
    Texture2D terrainTexture,
    float2 uv
)
{
    // 通常のテクスチャ
    float3 primaryColor =
        terrainTexture.Sample(
            modelSampler,
            uv
        ).rgb;

    if (!ENABLE_TERRAIN_ANTI_TILING)
    {
        return primaryColor;
    }

    // 異なるスケール・位置のテクスチャ
    float2 secondaryUV =
        uv * TERRAIN_SECONDARY_SCALE
        + float2(0.37f, 0.61f);

    float3 secondaryColor =
        terrainTexture.Sample(
            modelSampler,
            secondaryUV
        ).rgb;

    // 場所によってブレンド割合を変える
    float blendNoise = TerrainNoise(
        uv * TERRAIN_ANTI_TILING_NOISE_SCALE
        + float2(17.0f, 31.0f)
    );

    float blendFactor = smoothstep(
        0.3f,
        0.7f,
        blendNoise
    );

    return lerp(
        primaryColor,
        secondaryColor,
        blendFactor
    );
}


// =========================
// Terrain Motion Vector
// =========================

float2 CalculateTerrainMotionVector(
    float3 worldPosition
)
{
    float4 worldPos =
        float4(worldPosition, 1.0f);

    // 現在のクリップ座標
    float4 currentClip = mul(
        worldPos,
        currentViewProjection
    );

    // 前フレームのクリップ座標
    float4 previousClip = mul(
        worldPos,
        previousViewProjection
    );

    // カメラ背面などの無効な座標を除外
    if (currentClip.w <= 0.0001f ||
        previousClip.w <= 0.0001f)
    {
        return float2(0.0f, 0.0f);
    }

    // 透視除算
    float2 currentNDC =
        currentClip.xy / currentClip.w;

    float2 previousNDC =
        previousClip.xy / previousClip.w;

    // NDCからスクリーンUVへの変換
    float2 currentUV =
        currentNDC * float2(0.5f, -0.5f)
        + 0.5f;

    float2 previousUV =
        previousNDC * float2(0.5f, -0.5f)
        + 0.5f;

    // 画面上の移動方向と移動量
    return currentUV - previousUV;
}

// =========================
// Normal Offset Bias
// =========================

float3 CalculateShadowReceiverPosition(
    float3 worldPosition,
    float3 normal,
    float3 lightDir,
    float normalBias
)
{
    float3 N = normalize(normal);
    float3 L = normalize(-lightDir);

    float NdotL = saturate(dot(N, L));

    // 光に対する面の傾斜
    float slopeFactor = sqrt(
        saturate(1.0f - NdotL * NdotL)
    );

    float offset =
        normalBias * slopeFactor;

    return worldPosition + N * offset;
}

// =========================
// Cascade Selection
// =========================

int GetShadowCascadeIndex(float viewZ)
{
    if (shadowEnabled == 0)
    {
        return -1;
    }

    float viewDepth = abs(viewZ);

    if (cascadeCount > 0 &&
        viewDepth <= cascadeFarDepths.x)
    {
        return 0;
    }

    if (cascadeCount > 1 &&
        viewDepth <= cascadeFarDepths.y)
    {
        return 1;
    }

    if (cascadeCount > 2 &&
        viewDepth <= cascadeFarDepths.z)
    {
        return 2;
    }

    // シャドウ描画距離外
    return -1;
}

// =========================
// Hardware PCF 3x3
// =========================

float CalculateHardwarePCF(
    float2 shadowUV,
    float currentDepth,
    int cascadeIndex,
    float2 shadowSize
)
{
    // =========================
    // Receiver Bias
    // =========================

    float appliedReceiverBias = receiverBias;

    if (terrainMode == 1)
    {
        appliedReceiverBias *=
            TERRAIN_RECEIVER_BIAS_MULTIPLIER;
    }
    else
    {
        appliedReceiverBias *=
            MODEL_RECEIVER_BIAS_MULTIPLIER;
    }

    // =========================
    // PCF Radius
    // =========================

    float pcfRadius = MODEL_PCF_RADIUS;

    if (terrainMode == 1)
    {
        pcfRadius = TERRAIN_PCF_RADII[cascadeIndex];
    }

    // =========================
    // Single Comparison Sample
    // =========================

    if (pcfRadius <= 0.0f)
    {
        return shadowMap.SampleCmpLevelZero(
            shadowSampler,
            float3(shadowUV, cascadeIndex),
            currentDepth - appliedReceiverBias
        );
    }

    // =========================
    // Hardware PCF 3x3
    // =========================

    float2 texelSize = 1.0f / shadowSize;

    float shadowFactor = 0.0f;

    [unroll]
    for (int y = -1; y <= 1; ++y)
    {
        [unroll]
        for (int x = -1; x <= 1; ++x)
        {
            float2 offset =
                float2(x, y)
                * texelSize
                * pcfRadius;

            shadowFactor +=
                shadowMap.SampleCmpLevelZero(
                    shadowSampler,
                    float3(
                        shadowUV + offset,
                        cascadeIndex
                    ),
                    currentDepth - appliedReceiverBias
                );
        }
    }

    return shadowFactor / 9.0f;
}

// =========================
// Sample Shadow Cascade
// =========================

float SampleShadowCascade(
    float3 worldPosition,
    float3 normal,
    int cascadeIndex,
    float2 shadowSize
)
{
    // =========================
    // Normal Offset Bias
    // =========================

    float normalBias =
    cascadeNormalBiases[cascadeIndex];

    // 地形と通常モデルで補正量を分ける
    if (terrainMode == 1)
    {
        normalBias *=
        TERRAIN_NORMAL_BIAS_MULTIPLIER;
    }
    else
    {
        normalBias *=
        MODEL_NORMAL_BIAS_MULTIPLIER;
    }

    float3 receiverPosition =
    CalculateShadowReceiverPosition(
        worldPosition,
        normal,
        lightDirection,
        normalBias
    );

    float4 lightClip = mul(
        float4(receiverPosition, 1.0f),
        lightViewProjection[cascadeIndex]
    );

    if (lightClip.w <= 0.00001f)
    {
        return 1.0f;
    }

    float3 lightNDC =
        lightClip.xyz / lightClip.w;

    float2 shadowUV =
        lightNDC.xy
        * float2(0.5f, -0.5f)
        + 0.5f;

    // Shadow Map Bounds
    if (any(shadowUV < 0.0f) ||
        any(shadowUV > 1.0f) ||
        lightNDC.z < 0.0f ||
        lightNDC.z > 1.0f)
    {
        return 1.0f;
    }

    return CalculateHardwarePCF(
        shadowUV,
        lightNDC.z,
        cascadeIndex,
        shadowSize
    );
}


// =========================
// Cascaded Shadow Factor
// =========================

float CalculateShadowFactor(
    float3 worldPosition,
    float3 normal,
    float viewZ
)
{
    int cascadeIndex =
        GetShadowCascadeIndex(viewZ);

    if (cascadeIndex < 0)
    {
        return 1.0f;
    }

    uint shadowWidth;
    uint shadowHeight;
    uint shadowLayers;

    shadowMap.GetDimensions(
        shadowWidth,
        shadowHeight,
        shadowLayers
    );

    float2 shadowSize =
        float2(shadowWidth, shadowHeight);

    float shadowFactor =
        SampleShadowCascade(
            worldPosition,
            normal,
            cascadeIndex,
            shadowSize
        );

    // =========================
    // Cascade Blending
    // =========================

    float viewDepth = abs(viewZ);

    // 最後のカスケードは対象外
    [branch]
    if (cascadeIndex + 1 < cascadeCount)
    {
        float blendStart =
            cascadeBlendStarts[cascadeIndex];

        float blendEnd =
            cascadeFarDepths[cascadeIndex];

        [branch]
        if (blendEnd > blendStart &&
            viewDepth > blendStart)
        {
            float blendWeight = smoothstep(
                blendStart,
                blendEnd,
                viewDepth
            );

            float nextShadowFactor =
                SampleShadowCascade(
                    worldPosition,
                    normal,
                    cascadeIndex + 1,
                    shadowSize
                );

            shadowFactor = lerp(
                shadowFactor,
                nextShadowFactor,
                blendWeight
            );
        }
    }

    // =========================
    // Shadow Distance Fade
    // =========================

    if (distanceFadeEnd > distanceFadeStart)
    {
        float fadeWeight = smoothstep(
        distanceFadeStart,
        distanceFadeEnd,
        viewDepth
    );

        shadowFactor = lerp(
        shadowFactor,
        1.0f,
        fadeWeight
    );
    }

    return shadowFactor;
}

float4 ShadeModel(PS_INPUT input)
{
    float4 baseColor;

    if (useTexture == 1)
    {
        baseColor =
        modelTexture.Sample(
            modelSampler,
            input.uv
        );
    }
    else
    {
        baseColor =
        diffuseColor;
    }
    
    
// =========================
// Lightweight Terrain Shading
// =========================

    if (terrainMode == 1)
    {
        float3 N = normalize(input.normal);
        float3 L = normalize(-lightDirection);

    // 太陽光による簡易拡散反射
        float NdotL = saturate(dot(N, L));

    // 斜面の険しさ
            float slope = 1.0f - saturate(N.y);
    
    // 高さによる岩肌の割合
            float rockByHeight =
        smoothstep(25.0f, 80.0f,
                   input.worldPosition.y);
    
    // 傾斜による岩肌の割合
            float rockBySlope =
        smoothstep(0.08f, 0.35f, slope);
    
    // 標高の影響を抑え、傾斜を優先する
            float rockBlend =
        max(
            rockByHeight * 0.25f,
            rockBySlope
        );
        
        // =========================
// Terrain Material Debug
// =========================

        if (DEBUG_TERRAIN_MATERIAL_BLEND)
        {
            return float4(
        rockBlend,
        rockBlend,
        rockBlend,
        1.0f
    );
        }
    
    // マップごとに設定されたカラー
        float3 grassColor =
    terrainGroundColor.rgb;

        float3 rockColor =
    terrainRockColor.rgb;


// =========================
// Terrain Texture
// =========================

// Triplanar用の共通の重み
        float3 texWeights = abs(N);

        texWeights *= texWeights;
        texWeights *= texWeights;

        texWeights /= max(
        texWeights.x +
        texWeights.y +
        texWeights.z,
        0.0001f
        );

// =========================
// Rock Texture
// =========================

        float3 texturedRockColor = rockColor;

        if (useTerrainRockTexture == 1)
        {
            float3 rockX = SampleTerrainAntiTiling(
            terrainRockTexture,
            input.worldPosition.yz * terrainRockScale
        );
        
                    float3 rockY = SampleTerrainAntiTiling(
            terrainRockTexture,
            input.worldPosition.xz * terrainRockScale
        );
        
                    float3 rockZ = SampleTerrainAntiTiling(
            terrainRockTexture,
            input.worldPosition.xy * terrainRockScale
        );

            float3 rockSample =
        rockX * texWeights.x +
        rockY * texWeights.y +
        rockZ * texWeights.z;

            const float rockTextureStrength = 0.85f;

            texturedRockColor = lerp(
        rockColor,
        rockSample,
        rockTextureStrength
    );
        }

// =========================
// Ground Texture
// =========================

        float3 texturedGroundColor = grassColor;

        if (useTerrainGroundTexture == 1)
        {
            float3 groundX = SampleTerrainAntiTiling(
            terrainGroundTexture,
            input.worldPosition.yz * terrainGroundScale
        );
        
                    float3 groundY = SampleTerrainAntiTiling(
            terrainGroundTexture,
            input.worldPosition.xz * terrainGroundScale
        );
        
                    float3 groundZ = SampleTerrainAntiTiling(
            terrainGroundTexture,
            input.worldPosition.xy * terrainGroundScale
        );

            float3 groundSample =
        groundX * texWeights.x +
        groundY * texWeights.y +
        groundZ * texWeights.z;

            const float groundTextureStrength = 0.85f;

            texturedGroundColor = lerp(
        grassColor,
        groundSample,
        groundTextureStrength
    );
        }

// =========================
// Terrain Texture Blend
// =========================

// 標高と傾斜に応じて地表と岩肌を合成
        float3 terrainColor = lerp(
    texturedGroundColor,
    texturedRockColor,
    rockBlend
);

// =========================
// Terrain Lighting
// =========================
// =========================
// Terrain Shadow
// =========================

        float shadowFactor =
    CalculateShadowFactor(
        input.worldPosition,
        N,
        input.viewZ
    );
        
        // =========================
        // Shadow Debug
        // =========================

        if (shadowDebugMode == 1)
        {
            int index =
        GetShadowCascadeIndex(input.viewZ);

            if (index == 0)
            {
                return float4(1.0f, 0.0f, 0.0f, 1.0f);
            }

            if (index == 1)
            {
                return float4(0.0f, 1.0f, 0.0f, 1.0f);
            }

            if (index == 2)
            {
                return float4(0.0f, 0.0f, 1.0f, 1.0f);
            }

            return float4(0.2f, 0.2f, 0.2f, 1.0f);
        }

        if (shadowDebugMode == 2)
        {
            return float4(
        shadowFactor,
        shadowFactor,
        shadowFactor,
        1.0f
    );
        }

    // 環境光
    float ambientLighting = TERRAIN_AMBIENT_STRENGTH;

    // 太陽からの直接光
    float directLighting =
        TERRAIN_DIRECT_STRENGTH
        * pow(NdotL, TERRAIN_DIFFUSE_POWER)
        * shadowFactor;

        const float3 skyAmbientColor =
    GetSceneSkyAmbientColor(
        float3(1.0f, 1.0f, 1.0f)
    );

        float3 lighting =
    ambientLighting * skyAmbientColor
    + directLighting * lightColor;

        float3 litTerrainColor =
    terrainColor
    * lighting
    * hitBrightness;

    // =========================
    // Distance Fog
    // =========================

    // カメラから地形までの距離
        float cameraDistance = distance(
        cameraPosition,
        input.worldPosition
    );
        
    // ==========================
    // Aerial Perspective Coordinate Debug
    // ==========================
    // Aerial Perspective Debug
    // ==========================

        if (DEBUG_TERRAIN_AP_MODE != 0)
        {
    // ==========================
    // Check LUT Availability
    // ==========================

            if (AP_LUT_READY < 0.5f)
            {
                return float4(
            1.0f, 0.0f, 1.0f, 1.0f
        );
            }

    // ==========================
    // Compute LUT Coordinates
    // ==========================

            const float2 screenUV =
        GetAerialPerspectiveScreenUV(
            input.position.xy
        );

            const float3 apUVW =
        GetAerialPerspectiveLUTUVW(
            input.position.xy,
            cameraDistance
        );

    // ==========================
    // Validate Coordinates
    // ==========================

            const bool validCoordinates =
        all(isfinite(screenUV)) &&
        all(isfinite(apUVW)) &&
        isfinite(cameraDistance) &&
        all(screenUV >= -0.001f) &&
        all(screenUV <= 1.001f) &&
        all(apUVW >= 0.0f) &&
        all(apUVW <= 1.0f) &&
        AP_WORLD_UNIT_KM > 0.0f &&
        AP_MAX_DISTANCE_KM > 0.0f &&
        AP_LUT_DEPTH >= 2.0f;

            if (!validCoordinates)
            {
                return float4(
            1.0f, 0.0f, 1.0f, 1.0f
        );
            }
            
    // ==========================
    // Mode 6 : Raw Sky View LUT
    // ==========================

            if (DEBUG_TERRAIN_AP_MODE == 6)
            {
                if (SCENE_SKY_VIEW_READY < 0.5f)
                {
                    return float4(
            1.0f, 0.0f, 1.0f, 1.0f
        );
                }

                const float4 skyValue =
        SkyViewSceneLUT.SampleLevel(
            SkyViewSceneSampler,
            saturate(screenUV),
            0.0f
        );

                const bool validSky =
        all(isfinite(skyValue.rgb)) &&
        all(skyValue.rgb >= 0.0f);

                if (!validSky)
                {
                    return float4(
            1.0f, 0.0f, 1.0f, 1.0f
        );
                }

                return float4(
        skyValue.rgb,
        1.0f
    );
            }
            
    // ==========================
    // Mode 7 : Directional Sky Radiance
    // ==========================

            if (DEBUG_TERRAIN_AP_MODE == 7)
            {
                float3 skyColor;

                const bool validSky =
        TrySampleSceneSkyViewLUT(
            input.worldPosition,
            skyColor
        );

                if (!validSky)
                {
                    return float4(
            1.0f,
            0.0f,
            1.0f,
            1.0f
        );
                }

                return float4(
        skyColor,
        1.0f
    );
            }

    // ==========================
    // Mode 1 : Screen UV
    // ==========================

            if (DEBUG_TERRAIN_AP_MODE == 1)
            {
                return float4(
            apUVW.x,
            apUVW.y,
            0.0f,
            1.0f
        );
            }

    // ==========================
    // Mode 2 : LUT Depth Coordinate
    // ==========================

            if (DEBUG_TERRAIN_AP_MODE == 2)
            {
                return float4(
            apUVW.z,
            apUVW.z,
            apUVW.z,
            1.0f
        );
            }

    // ==========================
    // Sample Aerial Perspective LUT
    // ==========================

            float3 inScattering;
            float3 transmittance;

            const bool validLUT =
        TrySampleAerialPerspectiveLUT(
            apUVW,
            inScattering,
            transmittance
        );

            if (!validLUT)
            {
                return float4(
            1.0f, 0.0f, 1.0f, 1.0f
        );
            }

    // ==========================
    // Mode 3 : In-scattering
    // ==========================

            if (DEBUG_TERRAIN_AP_MODE == 3)
            {
                return float4(
            inScattering,
            1.0f
        );
            }

    // ==========================
    // Mode 4 : Transmittance
    // ==========================

            if (DEBUG_TERRAIN_AP_MODE == 4)
            {
                return float4(
            transmittance,
            1.0f
        );
            }

    // ==========================
    // Mode 5 : LUT Validation
    // ==========================

            if (DEBUG_TERRAIN_AP_MODE == 5)
            {
                return float4(
            0.0f, 1.0f, 0.0f, 1.0f
        );
            }
        }

// =========================
// Terrain Surface Detail
// Triplanar Mapping
// =========================

// カメラからの距離に応じて
// 細かな模様を徐々に弱くする
        float detailFade =
    1.0f - smoothstep(
        300.0f,
        1000.0f,
        cameraDistance
    );

// =========================
// Triplanar Blend Weights
// =========================

// 法線の向きから各投影面の割合を計算
        float3 blendWeights = abs(N);

// 重みを強調して不要な投影の混合を減らす
        blendWeights *= blendWeights;
        blendWeights *= blendWeights;

// 重みを正規化
        float weightSum = max(
    blendWeights.x +
    blendWeights.y +
    blendWeights.z,
    0.0001f
);

        blendWeights /= weightSum;

// =========================
// Triplanar Noise
// =========================

// ワールド座標基準の模様の大きさ
        const float detailScale = 0.055f;

// X方向からの投影
        float noiseX = TerrainNoise(
    input.worldPosition.yz * detailScale
);

// Y方向からの投影（上面）
        float noiseY = TerrainNoise(
    input.worldPosition.xz * detailScale
);

// Z方向からの投影
        float noiseZ = TerrainNoise(
    input.worldPosition.xy * detailScale
);

// 法線の向きに応じて3方向を合成
        float noise =
    noiseX * blendWeights.x +
    noiseY * blendWeights.y +
    noiseZ * blendWeights.z;

// =========================
// Detail Strength
// =========================

// 岩肌は草地より模様を強める
        float detailStrength = lerp(
    0.12f,
    0.30f,
    rockBlend
);

        float detailVariation =
    (noise - 0.5f)
    * detailStrength
    * detailFade;

// 既存ライティング結果に適用
        litTerrainColor *=
    1.0f + detailVariation;
        
        // =========================
// Near Surface Detail
// =========================

        if (ENABLE_TERRAIN_NEAR_DETAIL)
        {
            float3 detailPosition =
        input.worldPosition
        * TERRAIN_NEAR_DETAIL_SCALE;

    // Triplanar Noise
            float nearNoiseX = TerrainNoise(
        detailPosition.yz
    );

            float nearNoiseY = TerrainNoise(
        detailPosition.xz
    );

            float nearNoiseZ = TerrainNoise(
        detailPosition.xy
    );

    // 既存のTriplanar Blend Weightsを再利用
            float nearNoise =
        nearNoiseX * blendWeights.x +
        nearNoiseY * blendWeights.y +
        nearNoiseZ * blendWeights.z;

    // 距離によるフェード
            float nearDetailFade =
        1.0f - smoothstep(
            TERRAIN_NEAR_DETAIL_FADE_START,
            TERRAIN_NEAR_DETAIL_FADE_END,
            cameraDistance
        );

    // 画面上で細かくなりすぎる模様を抑制
            float pixelFootprint = max(
        length(ddx(detailPosition)),
        length(ddy(detailPosition))
    );

            float antiAliasFade =
        1.0f - smoothstep(
            0.25f,
            0.75f,
            pixelFootprint
        );

    // 明暗変化を計算
            float nearVariation =
        (nearNoise - 0.5f)
        * TERRAIN_NEAR_DETAIL_STRENGTH
        * nearDetailFade
        * antiAliasFade;

            litTerrainColor *=
        1.0f + nearVariation;
        }
        
// =========================
// Large Scale Terrain Detail
// =========================

// 大きな模様のスケール
        const float largeDetailScale = 0.008f;

// 3方向から大きなノイズを生成
        float largeNoiseX = TerrainNoise(
    input.worldPosition.yz * largeDetailScale
);

        float largeNoiseY = TerrainNoise(
    input.worldPosition.xz * largeDetailScale
);

        float largeNoiseZ = TerrainNoise(
    input.worldPosition.xy * largeDetailScale
);

// Triplanar Mappingで合成
        float largeNoise =
    largeNoiseX * blendWeights.x +
    largeNoiseY * blendWeights.y +
    largeNoiseZ * blendWeights.z;

// 岩肌の色変化をやや強めに設定
        float largeDetailStrength = lerp(
    0.14f,
    0.32f,
    rockBlend
);

// 大きな色のばらつきを追加
        float largeVariation =
    (largeNoise - 0.5f)
    * largeDetailStrength;

        litTerrainColor *=
    1.0f + largeVariation;

    // =========================
    // Macro Color Variation
    // =========================

        if (ENABLE_TERRAIN_MACRO_COLOR)
        {
    // ワールド座標を基準に
    // 広範囲の色変化を生成
            float macroNoise = TerrainNoise(
        input.worldPosition.xz
        * TERRAIN_MACRO_COLOR_SCALE
        + float2(23.0f, 47.0f)
    );

    // 色の変化を滑らかにする
            float macroBlend = smoothstep(
        0.25f,
        0.75f,
        macroNoise
    );

            float3 macroTint = lerp(
        TERRAIN_MACRO_DARK_TINT,
        TERRAIN_MACRO_LIGHT_TINT,
        macroBlend
    );

    // 色変化の強度を調整
            macroTint = lerp(
        float3(1.0f, 1.0f, 1.0f),
        macroTint,
        TERRAIN_MACRO_COLOR_STRENGTH
    );

            litTerrainColor *= macroTint;
        }


    // フォグが始まる距離と終わる距離
        const float fogStart = 1200.0f;
        const float fogEnd = 4500.0f;

        float fogFactor = smoothstep(
        fogStart,
        fogEnd,
        cameraDistance
    );

    // 空の地平線付近に合わせた色
    float3 fogColor = float3(
    145.0f / 255.0f,
    190.0f / 255.0f,
    220.0f / 255.0f
    );


// ==========================
// Terrain Atmosphere
// ==========================

        const float3 finalTerrainColor =
    ApplyTerrainAtmosphere(
        litTerrainColor,
        input.worldPosition,
        input.position.xy,
        cameraDistance,
        fogColor,
        fogFactor
    );

        return float4(
    finalTerrainColor,
    1.0f
);

    }

    float3 finalColor =
    baseColor.rgb;

    if (useLighting == 1)
    {
        float3 normal =
        normalize(input.normal);

        float3 viewDir =
        normalize(
            cameraPosition
            - input.worldPosition
        );

        float3 lightDir =
    normalize(
        lightDirection
    );

        float3 L =
    normalize(
        -lightDir
    );

        float3 V =
    viewDir;

        float3 H =
    normalize(
        V + L
    );

        float NdotL =
    saturate(
        dot(
            normal,
            L
        )
    );

        float NdotV =
    saturate(
        dot(
            normal,
            V
        )
    );

        float NdotH =
    saturate(
        dot(
            normal,
            H
        )
    );

        float VdotH =
    saturate(
        dot(
            V,
            H
        )
    );

    // -------------------------
// GGX Normal Distribution
// -------------------------

        const float PI =
    3.14159265f;

        float clampedRoughness =
    clamp(
        roughness,
        0.04f,
        1.0f
    );
        
        float clampedMetallic =
    saturate(
        metallic
    );

        float alpha =
    clampedRoughness
    * clampedRoughness;

        float alpha2 =
    alpha
    * alpha;

        float denominator =
    NdotH
    * NdotH
    * (alpha2 - 1.0f)
    + 1.0f;

        float D =
    alpha2
    /
    (
        PI
        * denominator
        * denominator
    );
        
    // -------------------------
// GGX Geometry
// -------------------------

        float k =
    (
        clampedRoughness
        + 1.0f
    );

        k =
    (
        k
        * k
    )
    / 8.0f;

        float Gv =
    NdotV
    /
    (
        NdotV
        * (1.0f - k)
        + k
    );

        float Gl =
    NdotL
    /
    (
        NdotL
        * (1.0f - k)
        + k
    );

        float G =
    Gv
    * Gl;

    // -------------------------
    // Diffuse
    // -------------------------

        float diffuse =
    NdotL;

    // -------------------------
    // Specular
    // -------------------------

        float3 F0 =
    lerp(
        float3(
            0.04f,
            0.04f,
            0.04f
        ),
        baseColor.rgb,
        clampedMetallic
    );

        float cosTheta =
    VdotH;

        float3 fresnel =
    F0
    + (1.0f - F0)
    * pow(
        1.0f - cosTheta,
        5.0f
    );
        
// -------------------------
// Energy Conserving Diffuse
// -------------------------
        
        float3 kS =
    fresnel;

        float3 kD =
    (1.0f - kS)
    * (1.0f - clampedMetallic);
        
        // -------------------------
// Hemisphere Ambient
// -------------------------

        float ambientSkyFactor =
    saturate(
        normal.y
        * 0.5f
        + 0.5f
    );

        float3 skyAmbientColor =
    GetSceneSkyAmbientColor(
        float3(
            1.00f,
            1.08f,
            1.20f
        )
    );

        float3 groundAmbientColor =
    float3(
        0.65f,
        0.72f,
        0.78f
    );

        float3 ambientColor =
    lerp(
        groundAmbientColor,
        skyAmbientColor,
        ambientSkyFactor
    );

        float3 ambientLight =
    kD
    * baseColor.rgb
    * ambientColor
    * ambientStrength;
        
// -------------------------
// Simple Environment Specular
// -------------------------

        float3 reflectionDir =
    reflect(
        -V,
        normal
    );

        float skyFactor =
    saturate(
        reflectionDir.y
        * 0.5f
        + 0.5f
    );

        float3 skyColor =
    float3(
        0.35f,
        0.50f,
        0.70f
    );

        float3 groundColor =
    float3(
        0.12f,
        0.12f,
        0.10f
    );

        float3 environmentColor =
    lerp(
        groundColor,
        skyColor,
        skyFactor
    );
        
        float3 averageEnvironmentColor =
    lerp(
        groundColor,
        skyColor,
        0.5f
    );

        environmentColor =
    lerp(
        environmentColor,
        averageEnvironmentColor,
        clampedRoughness
    );

        float3 environmentFresnel =
    F0
    + (1.0f - F0)
    * pow(
        1.0f - NdotV,
        5.0f
    );

        float3 environmentSpecular =
    environmentFresnel
    * environmentColor
    * ambientStrength;

        float3 diffuseLight =
    kD
    * baseColor.rgb
    * lightColor
    * lightIntensity
    * NdotL
    / PI;
        
// -------------------------
// Cook-Torrance Specular
// -------------------------

        float denominatorSpecular =
    max(
        4.0f
        * NdotV
        * NdotL,
        0.001f
    );

        float3 specularBRDF =
    (
        D
        * G
        * fresnel
    )
    / denominatorSpecular;

        float3 specularLight =
    specularBRDF
    * lightColor
    * lightIntensity
    * NdotL;


    // -------------------------
    // Final
    // -------------------------

// =========================
// Shadow Factor
// =========================

        float shadowFactor =
    CalculateShadowFactor(
        input.worldPosition,
        normal,
        input.viewZ
    );

// =========================
// Model Shadow Debug
// =========================

        if (shadowDebugMode == 1)
        {
            int index =
        GetShadowCascadeIndex(input.viewZ);

            if (index == 0)
            {
                return float4(1.0f, 0.0f, 0.0f, 1.0f);
            }

            if (index == 1)
            {
                return float4(0.0f, 1.0f, 0.0f, 1.0f);
            }

            if (index == 2)
            {
                return float4(0.0f, 0.0f, 1.0f, 1.0f);
            }

            return float4(0.2f, 0.2f, 0.2f, 1.0f);
        }

        if (shadowDebugMode == 2)
        {
            return float4(
        shadowFactor,
        shadowFactor,
        shadowFactor,
        1.0f
    );
        }

// =========================
// Final Lighting
// =========================

        finalColor =
    ambientLight
    + environmentSpecular
    + (diffuseLight + specularLight)
    * shadowFactor;
    }
    
// ==========================
// Model Atmosphere
// ==========================

    return ApplyModelAtmosphere(
    float4(
        finalColor * hitBrightness,
        baseColor.a
    ),
    input.worldPosition,
    input.position.xy
);
}


// =========================
// Main - MRT Output
// =========================

PS_OUTPUT main(PS_INPUT input)
{
    PS_OUTPUT output;

    // 通常のモデル描画
    output.color = ShadeModel(input);

    // 地形以外は移動量・マスクともに0
    output.motion = float4(
        0.0f, 0.0f, 0.0f, 0.0f
    );

    if (terrainMode == 1 &&
        terrainMotionDebugEnabled == 1)
    {
        float2 motionVector =
            CalculateTerrainMotionVector(
                input.worldPosition
            );

        // R・G：移動量
        // B：地形マスク
        // A：予備
        output.motion = float4(
            motionVector,
            1.0f,
            0.0f
        );
    }

    return output;
}
