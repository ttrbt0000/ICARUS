#pragma once

#include "../../World/Terrain/HeightmapTerrain.h"
#include "../../World/Stage/Stage.h"
#include "../../../Framework/Graphics/Model/Model.h"
#include "../../../Framework/Graphics/Model/ModelRenderer.h"

#include <CommonStates.h>
#include <DirectXCollision.h>
#include <WICTextureLoader.h>
#include <wrl/client.h>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

// Shared terrain rendering helpers. Each scene owns its resources.
namespace TerrainRender
{
    using Microsoft::WRL::ComPtr;
    using DirectX::SimpleMath::Matrix;
    using DirectX::SimpleMath::Vector3;

    inline void LoadTexture(
        ID3D11Device* device,
        ID3D11DeviceContext* context,
        const wchar_t* path,
        ComPtr<ID3D11ShaderResourceView>& texture,
        const char* errorMessage)
    {
        texture.Reset();
        if (!device || !path || path[0] == L'\0')
        {
            return;
        }

        const HRESULT hr = DirectX::CreateWICTextureFromFileEx(
            device, context, path, 0,
            D3D11_USAGE_DEFAULT,
            D3D11_BIND_SHADER_RESOURCE,
            0, 0,
            DirectX::WIC_LOADER_FORCE_SRGB,
            nullptr,
            texture.GetAddressOf()
        );

        if (FAILED(hr))
        {
            OutputDebugStringA(errorMessage);
            texture.Reset();
        }
    }

    inline void LoadTextures(
        ID3D11Device* device,
        const Stage::TerrainSettings& settings,
        ComPtr<ID3D11ShaderResourceView>& rockTexture,
        ComPtr<ID3D11ShaderResourceView>& groundTexture)
    {
        ComPtr<ID3D11DeviceContext> context;
        if (device)
        {
            device->GetImmediateContext(context.GetAddressOf());
        }

        LoadTexture(device, context.Get(), settings.rockTexturePath,
            rockTexture, "[Terrain] Rock Texture Load Failed!\n");
        LoadTexture(device, context.Get(), settings.groundTexturePath,
            groundTexture, "[Terrain] Ground Texture Load Failed!\n");

        if (rockTexture)
        {
            OutputDebugStringA("[Terrain] Rock Texture Loaded!\n");
            D3D11_SHADER_RESOURCE_VIEW_DESC desc{};
            rockTexture->GetDesc(&desc);
            if (desc.ViewDimension == D3D11_SRV_DIMENSION_TEXTURE2D)
            {
                OutputDebugStringA(("[Terrain] Rock MipLevels: "
                    + std::to_string(desc.Texture2D.MipLevels) + "\n").c_str());
            }
        }
        if (groundTexture)
        {
            OutputDebugStringA("[Terrain] Ground Texture Loaded!\n");
        }
    }

    inline std::unique_ptr<Model> CreateModel(
        ID3D11Device* device,
        const HeightmapTerrain& terrain,
        DirectX::BoundingBox* localBounds = nullptr)
    {
        if (!device || !terrain.IsLoaded() ||
            terrain.GetVertices().empty() || terrain.GetIndices().empty())
        {
            return nullptr;
        }

        std::vector<ModelVertex> vertices;
        vertices.reserve(terrain.GetVertices().size());
        for (const auto& source : terrain.GetVertices())
        {
            ModelVertex vertex{};
            vertex.position = source.position;
            vertex.normal = source.normal;
            vertex.uv = source.texcoord;
            vertices.push_back(vertex);
        }

        auto model = std::make_unique<Model>();
        const DirectX::XMFLOAT4 terrainColor(0.38f, 0.46f, 0.34f, 1.0f);
        if (!model->CreateFromMesh(device, vertices, terrain.GetIndices(), terrainColor))
        {
            OutputDebugStringA("[Terrain] Model Creation Failed!\n");
            return nullptr;
        }

        OutputDebugStringA("[Terrain] Model Created Successfully!\n");
        if (localBounds)
        {
            DirectX::BoundingBox::CreateFromPoints(
                *localBounds, vertices.size(),
                &vertices.front().position, sizeof(ModelVertex));
            OutputDebugStringA("[Terrain] Bounding Box Created!\n");
        }
        return model;
    }

    // Identical tile transforms for the color and shadow depth passes.
    template<class DrawTile>
    inline void ForEachTile(
        const HeightmapTerrain& terrain,
        const Vector3& referencePosition,
        float terrainYOffset,
        const DrawTile& drawTile)
    {
        const float tileSize = terrain.GetWorldSize();
        if (tileSize <= 0.0f)
        {
            return;
        }

        const float centerTileX =
            std::floor(referencePosition.x / tileSize + 0.5f) * tileSize;
        const float centerTileZ =
            std::floor(referencePosition.z / tileSize + 0.5f) * tileSize;

        constexpr int tileRadius = 2;
        for (int z = -tileRadius; z <= tileRadius; ++z)
        {
            for (int x = -tileRadius; x <= tileRadius; ++x)
            {
                const Matrix world = Matrix::CreateTranslation(
                    centerTileX + static_cast<float>(x) * tileSize,
                    terrainYOffset,
                    centerTileZ + static_cast<float>(z) * tileSize
                );
                drawTile(world);
            }
        }
    }

    inline void DrawTiles(
        ID3D11DeviceContext* context,
        ModelRenderer* renderer,
        DirectX::CommonStates* states,
        Model& model,
        const HeightmapTerrain& terrain,
        const Stage::TerrainSettings& settings,
        ID3D11ShaderResourceView* rockTexture,
        ID3D11ShaderResourceView* groundTexture,
        const Vector3& referencePosition,
        const Matrix& view,
        const Matrix& proj,
        float terrainYOffset = 0.0f)
    {
        if (!context || !renderer || !states)
        {
            return;
        }

        renderer->SetTerrainColors(settings.groundColor, settings.rockColor);
        ForEachTile(terrain, referencePosition, terrainYOffset,
            [&](const Matrix& world)
            {
                renderer->Draw(
                    context, model, world, view, proj,
                    states->AnisotropicWrap(),
                    1.0f, true, true,
                    rockTexture, settings.rockTextureScale,
                    groundTexture, settings.groundTextureScale
                );
            });
    }
}
