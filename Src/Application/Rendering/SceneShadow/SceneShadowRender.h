#pragma once

#include "../../Config/FlightTuning.h"
#include "../Terrain/TerrainRender.h"
#include "../Aircraft/AircraftRender.h"
#include "../../../Framework/Graphics/Shadow/ShadowMap.h"
#include "../../../Framework/Graphics/Model/ModelRenderer.h"
#include "../../DebugTools/DebugSettings.h"

#include <CommonStates.h>
#include <wrl/client.h>
#include <memory>

// Shared CSM pass. Each scene owns its own ShadowMap and selects its casters.
namespace SceneShadowRender
{
    using DirectX::SimpleMath::Matrix;
    using DirectX::SimpleMath::Vector3;
    using Microsoft::WRL::ComPtr;

    inline std::unique_ptr<ShadowMap> Create(ID3D11Device* device)
    {
        static_assert(FlightTuning::Shadow::CascadeCount == ShadowBuffer::MaxCascades);
        if (!device || !FlightTuning::Shadow::Enabled)
        {
            return nullptr;
        }

        auto map = std::make_unique<ShadowMap>();
        if (!map->Initialize(
            device,
            FlightTuning::Shadow::Resolution,
            FlightTuning::Shadow::CascadeCount,
            FlightTuning::Shadow::DepthBias,
            FlightTuning::Shadow::SlopeScaledDepthBias,
            FlightTuning::Shadow::DepthBiasClamp))
        {
            OutputDebugStringA("[SceneShadowRender] ShadowMap Initialize Failed!\n");
            return nullptr;
        }

        // Initialize GPU Profiling
        if (FlightTuning::Shadow::EnableGPUProfiling)
        {
            if (!map->InitializeGPUProfiling(
                device,
                FlightTuning::Shadow::GPUProfilingSampleCount))
            {
                OutputDebugStringA(
                    "[Shadow GPU] Profiling Initialization Failed!\n"
                );
            }
        }

        return map;
    }

    inline void DrawTerrainDepth(
        ID3D11DeviceContext* context,
        ModelRenderer* renderer,
        const Model& model,
        const HeightmapTerrain& terrain,
        const DirectX::BoundingBox& localBounds,
        const Vector3& referencePosition,
        float terrainYOffset,
        const CascadeLightMatrices& matrices,
        float cullingMargin)
    {
        TerrainRender::ForEachTile(terrain, referencePosition, terrainYOffset,
            [&](const Matrix& world)
            {
                if (FlightTuning::Shadow::TerrainCullingEnabled)
                {
                    DirectX::BoundingBox lightBounds{};
                    localBounds.Transform(lightBounds, world * matrices.viewProjection);
                    const auto& c = lightBounds.Center;
                    const auto& e = lightBounds.Extents;
                    if (c.x + e.x < -1.0f - cullingMargin ||
                        c.x - e.x >  1.0f + cullingMargin ||
                        c.y + e.y < -1.0f - cullingMargin ||
                        c.y - e.y >  1.0f + cullingMargin)
                    {
                        return;
                    }
                }
                renderer->DrawDepth(context, model, world,
                    matrices.view, matrices.projection);
            });
    }

    inline void DrawAircraftDepth(
        ID3D11DeviceContext* context,
        ModelRenderer* renderer,
        const Model& model,
        const Matrix& modelCorrection,
        const Aircraft& aircraft,
        const CascadeLightMatrices& matrices)
    {
        if (aircraft.IsDestroyed())
        {
            return;
        }

        const Matrix world =
            AircraftRender::CreateWorldMatrix(
                modelCorrection, aircraft);

        renderer->DrawDepth(
            context, model, world,
            matrices.view, matrices.projection);
    }

    // Returns false when no valid shadow map was rendered this frame.
    template<class DrawCasters>
    inline bool Render(
        ShadowMap* map,
        ID3D11DeviceContext* context,
        ModelRenderer* renderer,
        DirectX::CommonStates* states,
        const Matrix& view,
        const Matrix& projection,
        const Vector3& lightDirection,
        const DrawCasters& drawCasters)
    {
        if (!DebugSettings::Graphics::ShadowMap)
        {
            return false;
        }

        if (!map || !context || !renderer || !states ||
            !map->UpdateCascadeFrusta(view, projection,
                FlightTuning::Shadow::CascadeSplitRatios,
                FlightTuning::Shadow::CascadeCount,
                FlightTuning::Shadow::MaxShadowDistance,
                FlightTuning::Shadow::CascadeBlendRatio) ||
            !map->UpdateCascadeLightMatrices(lightDirection,
                FlightTuning::Shadow::CasterDepthPadding) ||
            !map->HasCascadeFrusta() || !map->HasCascadeLightMatrices())
        {
            return false;
        }

        const UINT cascadeCount = map->GetCascadeCount();
        const auto& matrices = map->GetCascadeLightMatrices();
        if (cascadeCount == 0 || matrices.size() < cascadeCount || map->GetResolution() == 0)
        {
            return false;
        }
        for (UINT i = 0; i < cascadeCount; ++i)
        {
            if (!map->GetDSV(i)) return false;
        }

        // Save all RTV slots, not just slot 0 (terrain motion vectors may use MRT).
        ID3D11RenderTargetView* previousRTVs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
        ComPtr<ID3D11RenderTargetView> savedRTVs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT];
        ComPtr<ID3D11DepthStencilView> previousDSV;
        context->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,
            previousRTVs, previousDSV.GetAddressOf());
        UINT rtvCount = 0;
        for (UINT i = 0; i < D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT; ++i)
        {
            savedRTVs[i].Attach(previousRTVs[i]);
            if (previousRTVs[i]) rtvCount = i + 1;
        }

        D3D11_VIEWPORT previousViewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]{};
        UINT viewportCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
        context->RSGetViewports(&viewportCount, previousViewports);

        ComPtr<ID3D11DepthStencilState> previousDepthState;
        ComPtr<ID3D11RasterizerState> previousRasterState;
        UINT previousStencilRef = 0;
        context->OMGetDepthStencilState(previousDepthState.GetAddressOf(), &previousStencilRef);
        context->RSGetState(previousRasterState.GetAddressOf());

        // The same texture cannot be bound for sampling and depth writing.
        ID3D11ShaderResourceView* nullSRV = nullptr;
        context->PSSetShaderResources(3, 1, &nullSRV);
        context->RSSetViewports(1, &map->GetViewport());
        context->OMSetDepthStencilState(states->DepthDefault(), 0);
        context->RSSetState(map->GetRasterizerState());

        const float cullingMargin =
            4.0f / static_cast<float>(map->GetResolution());

        // GPU Profiling Start
        const bool measureGPUTime =
            FlightTuning::Shadow::EnableGPUProfiling &&
            map->BeginGPUProfiling(context);

        for (UINT i = 0; i < cascadeCount; ++i)
        {
            ID3D11DepthStencilView* dsv = map->GetDSV(i);

            context->OMSetRenderTargets(0, nullptr, dsv);

            context->ClearDepthStencilView(
                dsv, D3D11_CLEAR_DEPTH, 1.0f, 0
            );

            drawCasters(matrices[i], cullingMargin);
        }

        // GPU Profiling End
        if (measureGPUTime)
        {
            map->EndGPUProfiling(context);
        }

        context->OMSetRenderTargets(rtvCount, rtvCount ? previousRTVs : nullptr, previousDSV.Get());
        context->RSSetViewports(viewportCount, viewportCount ? previousViewports : nullptr);
        context->OMSetDepthStencilState(previousDepthState.Get(), previousStencilRef);
        context->RSSetState(previousRasterState.Get());
        return true;
    }

    inline void Bind(
        ModelRenderer* renderer,
        const ShadowMap* map)
    {
        if (!renderer) return;

        const ShadowFilterSettings filterSettings
        {
            FlightTuning::Shadow::ModelNormalBiasMultiplier,
            FlightTuning::Shadow::ModelReceiverBiasMultiplier,
            FlightTuning::Shadow::TerrainNormalBiasMultiplier,
            FlightTuning::Shadow::TerrainReceiverBiasMultiplier,

            FlightTuning::Shadow::ModelPCFRadius,

            {
                FlightTuning::Shadow::TerrainPCFRadii[0],
                FlightTuning::Shadow::TerrainPCFRadii[1],
                FlightTuning::Shadow::TerrainPCFRadii[2]
            }
        };

        renderer->SetShadowMap(
            map,
            FlightTuning::Shadow::ReceiverBias,
            DebugSettings::Graphics::ShadowDebugMode,
            FlightTuning::Shadow::NormalBiasScale,
            FlightTuning::Shadow::DistanceFadeRatio,
            filterSettings
        );
    }

    inline void Clear(ID3D11DeviceContext* context, ModelRenderer* renderer)
    {
        if (renderer) renderer->SetShadowMap(nullptr);
        if (context)
        {
            ID3D11ShaderResourceView* nullSRV = nullptr;
            context->PSSetShaderResources(3, 1, &nullSRV);
        }
    }
}
