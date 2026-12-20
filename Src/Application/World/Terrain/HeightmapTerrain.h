
#pragma once

#include <DirectXMath.h>
#include <cstdint>
#include <string>
#include <vector>

class HeightmapTerrain
{
public:
    HeightmapTerrain() = default;
    ~HeightmapTerrain() = default;

    struct TerrainVertex
    {
        DirectX::XMFLOAT3 position;
        DirectX::XMFLOAT3 normal;
        DirectX::XMFLOAT2 texcoord;
    };

    // 地形メッシュの生成
    bool GenerateMesh(
        uint32_t gridResolution,
        float worldSize,
        float heightScale
    );

    // 生成した頂点とインデックス
    const std::vector<TerrainVertex>& GetVertices() const
    {
        return m_vertices;
    }

    const std::vector<uint32_t>& GetIndices() const
    {
        return m_indices;
    }

    // UV座標から高さを取得（繰り返し対応）
    float SampleHeight(float u, float v) const;

    // ハイトマップ画像を読み込む
    bool LoadFromFile(const std::wstring& filePath);

    // 画像の幅・高さ
    uint32_t GetWidth() const { return m_width; }
    uint32_t GetHeight() const { return m_height; }

    // 0.0 ～ 1.0 の高さを取得
    float GetNormalizedHeight(
        uint32_t x,
        uint32_t z
    ) const;


    float GetWorldSize() const
    {
        return m_worldSize;
    }

    bool GetHeightAtWorld(
        float worldX,
        float worldZ,
        float& outHeight
    ) const;


    bool IsLoaded() const
    {
        return !m_heights.empty();
    }

private:
    uint32_t m_width = 0;
    uint32_t m_height = 0;

    // CPU側に保持する高さデータ
    std::vector<float> m_heights;

    std::vector<TerrainVertex> m_vertices;
    std::vector<uint32_t> m_indices;

    // 地形1タイルのワールドサイズ
    float m_worldSize = 0.0f;

    // 地形メッシュの1辺の頂点数
    uint32_t m_gridResolution = 0;
};
