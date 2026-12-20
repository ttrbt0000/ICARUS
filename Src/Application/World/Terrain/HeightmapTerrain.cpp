
#include "pch.h"
#include "HeightmapTerrain.h"

#include <Windows.h>
#include <objbase.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <string>
#include <vector>

#include <algorithm>
#include <cmath>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

using Microsoft::WRL::ComPtr;

namespace
{
    // WICの使用に必要なCOM初期化
    struct ScopedCOM
    {
        bool valid = false;
        bool needUninitialize = false;

        ScopedCOM()
        {
            const HRESULT hr =
                CoInitializeEx(
                    nullptr,
                    COINIT_MULTITHREADED
                );

            valid =
                SUCCEEDED(hr) ||
                hr == RPC_E_CHANGED_MODE;

            needUninitialize = SUCCEEDED(hr);
        }

        ~ScopedCOM()
        {
            if (needUninitialize)
            {
                CoUninitialize();
            }
        }
    };
}


bool HeightmapTerrain::GenerateMesh(
    uint32_t gridResolution,
    float worldSize,
    float heightScale
)
{
    m_vertices.clear();
    m_indices.clear();

    m_worldSize = 0.0f;
    m_gridResolution = 0;

    if (!IsLoaded() ||
        gridResolution < 2 ||
        worldSize <= 0.0f ||
        heightScale <= 0.0f)
    {
        return false;
    }

    // 地形サイズを保存
    m_worldSize = worldSize;
    m_gridResolution = gridResolution;

    const uint32_t cells = gridResolution - 1;

    m_vertices.reserve(
        static_cast<size_t>(gridResolution) *
        gridResolution
    );

    m_indices.reserve(
        static_cast<size_t>(cells) *
        cells * 6
    );

    // =========================
    // Generate Vertices
    // =========================

    for (uint32_t z = 0; z < gridResolution; ++z)
    {
        for (uint32_t x = 0; x < gridResolution; ++x)
        {
            const float u =
                static_cast<float>(x) / cells;

            const float v =
                static_cast<float>(z) / cells;

            const float height =
                (SampleHeight(u, v) - 0.5f) * heightScale;

            TerrainVertex vertex{};

            vertex.position = {
                (u - 0.5f) * worldSize,
                height,
                (v - 0.5f) * worldSize
            };

            // 周囲の高さから地形の法線を計算
            const float uvStep = 1.0f / cells;
            const float worldStep = worldSize / cells;

            const float hLeft =
                (SampleHeight(u - uvStep, v) - 0.5f)
                * heightScale;

            const float hRight =
                (SampleHeight(u + uvStep, v) - 0.5f)
                * heightScale;

            const float hBack =
                (SampleHeight(u, v - uvStep) - 0.5f)
                * heightScale;

            const float hFront =
                (SampleHeight(u, v + uvStep) - 0.5f)
                * heightScale;

            DirectX::XMFLOAT3 normal{
                hLeft - hRight,
                2.0f * worldStep,
                hBack - hFront
            };

            const float length = std::sqrt(
                normal.x * normal.x +
                normal.y * normal.y +
                normal.z * normal.z
            );

            normal.x /= length;
            normal.y /= length;
            normal.z /= length;

            vertex.normal = normal;


            vertex.texcoord = { u, v };

            m_vertices.push_back(vertex);
        }
    }

    // =========================
    // Generate Indices
    // =========================

    for (uint32_t z = 0; z < cells; ++z)
    {
        for (uint32_t x = 0; x < cells; ++x)
        {
            const uint32_t i0 =
                z * gridResolution + x;

            const uint32_t i1 = i0 + 1;
            const uint32_t i2 = i0 + gridResolution;
            const uint32_t i3 = i2 + 1;

            // Triangle 1
            m_indices.push_back(i0);
            m_indices.push_back(i2);
            m_indices.push_back(i1);

            // Triangle 2
            m_indices.push_back(i1);
            m_indices.push_back(i2);
            m_indices.push_back(i3);
        }
    }

    OutputDebugStringA(
        ("[Terrain] Mesh Generated! Vertices: "
            + std::to_string(m_vertices.size())
            + " Indices: "
            + std::to_string(m_indices.size())
            + "\n").c_str()
    );

    return true;
}

float HeightmapTerrain::SampleHeight(
    float u,
    float v
) const
{
    if (!IsLoaded())
    {
        return 0.0f;
    }

    // UV座標を0～1の範囲で繰り返す
    u -= std::floor(u);
    v -= std::floor(v);

    const float px = u * m_width;
    const float pz = v * m_height;

    const uint32_t x0 =
        static_cast<uint32_t>(px) % m_width;

    const uint32_t z0 =
        static_cast<uint32_t>(pz) % m_height;

    const uint32_t x1 = (x0 + 1) % m_width;
    const uint32_t z1 = (z0 + 1) % m_height;

    const float tx = px - std::floor(px);
    const float tz = pz - std::floor(pz);

    const float h00 = GetNormalizedHeight(x0, z0);
    const float h10 = GetNormalizedHeight(x1, z0);
    const float h01 = GetNormalizedHeight(x0, z1);
    const float h11 = GetNormalizedHeight(x1, z1);

    const float h0 = h00 + (h10 - h00) * tx;
    const float h1 = h01 + (h11 - h01) * tx;

    return h0 + (h1 - h0) * tz;
}

bool HeightmapTerrain::LoadFromFile(
    const std::wstring& filePath
)
{
    m_width = 0;
    m_height = 0;
    m_heights.clear();

    ScopedCOM com;

    if (!com.valid)
    {
        return false;
    }

    // =========================
    // WIC Factory
    // =========================

    ComPtr<IWICImagingFactory> factory;

    HRESULT hr = CoCreateInstance(
        CLSID_WICImagingFactory,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(factory.GetAddressOf())
    );

    if (FAILED(hr))
    {
        return false;
    }

    // =========================
    // Image Decoder
    // =========================

    ComPtr<IWICBitmapDecoder> decoder;

    hr = factory->CreateDecoderFromFilename(
        filePath.c_str(),
        nullptr,
        GENERIC_READ,
        WICDecodeMetadataCacheOnLoad,
        decoder.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Terrain] Failed to open heightmap!\n"
        );
        return false;
    }

    ComPtr<IWICBitmapFrameDecode> frame;

    hr = decoder->GetFrame(
        0,
        frame.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    UINT width = 0;
    UINT height = 0;

    hr = frame->GetSize(&width, &height);

    if (FAILED(hr) ||
        width == 0 ||
        height == 0 ||
        width > 4096 ||
        height > 4096)
    {
        return false;
    }

    // =========================
    // Pixel Format
    // =========================

    GUID pixelFormat{};

    if (FAILED(frame->GetPixelFormat(&pixelFormat)))
    {
        return false;
    }

    bool is16Bit =
        IsEqualGUID(
            pixelFormat,
            GUID_WICPixelFormat16bppGray
        );

    const bool is8Bit =
        IsEqualGUID(
            pixelFormat,
            GUID_WICPixelFormat8bppGray
        );

    IWICBitmapSource* source = frame.Get();

    ComPtr<IWICFormatConverter> converter;

    // グレースケール以外の画像は8bitに変換
    if (!is16Bit && !is8Bit)
    {
        if (FAILED(factory->CreateFormatConverter(
            converter.GetAddressOf())))
        {
            return false;
        }

        BOOL canConvert = FALSE;

        hr = converter->CanConvert(
            pixelFormat,
            GUID_WICPixelFormat8bppGray,
            &canConvert
        );

        if (FAILED(hr) || !canConvert)
        {
            return false;
        }

        hr = converter->Initialize(
            frame.Get(),
            GUID_WICPixelFormat8bppGray,
            WICBitmapDitherTypeNone,
            nullptr,
            0.0,
            WICBitmapPaletteTypeCustom
        );

        if (FAILED(hr))
        {
            return false;
        }

        source = converter.Get();
    }

    // =========================
    // Read Pixels
    // =========================

    const UINT bytesPerPixel =
        is16Bit ? 2u : 1u;

    const UINT stride =
        width * bytesPerPixel;

    const UINT bufferSize =
        stride * height;

    std::vector<BYTE> pixels(bufferSize);

    hr = source->CopyPixels(
        nullptr,
        stride,
        bufferSize,
        pixels.data()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // =========================
    // Convert To Heights
    // =========================

    const size_t pixelCount =
        static_cast<size_t>(width) * height;

    m_heights.resize(pixelCount);

    for (size_t i = 0; i < pixelCount; ++i)
    {
        if (is16Bit)
        {
            // 16bitグレースケール
            const uint16_t value =
                static_cast<uint16_t>(pixels[i * 2])
                | (static_cast<uint16_t>(
                    pixels[i * 2 + 1]) << 8);

            m_heights[i] =
                static_cast<float>(value) / 65535.0f;
        }
        else
        {
            // 8bitグレースケール
            m_heights[i] =
                static_cast<float>(pixels[i]) / 255.0f;
        }
    }

    m_width = width;
    m_height = height;

    OutputDebugStringA(
        ("[Terrain] Heightmap Loaded: "
            + std::to_string(m_width)
            + " x "
            + std::to_string(m_height)
            + "\n").c_str()
    );

    return true;
}

float HeightmapTerrain::GetNormalizedHeight(
    uint32_t x,
    uint32_t z
) const
{
    if (x >= m_width ||
        z >= m_height ||
        m_heights.empty())
    {
        return 0.0f;
    }

    const size_t index =
        static_cast<size_t>(z) * m_width + x;

    return m_heights[index];
}


bool HeightmapTerrain::GetHeightAtWorld(
    float worldX,
    float worldZ,
    float& outHeight
) const
{
    outHeight = 0.0f;

    if (m_worldSize <= 0.0f ||
        m_gridResolution < 2 ||
        m_vertices.size() !=
        static_cast<size_t>(m_gridResolution)
        * m_gridResolution)
    {
        return false;
    }

    // =========================
    // World -> Tile UV
    // =========================

    // 地形タイルは原点を中心として配置
    float u = worldX / m_worldSize + 0.5f;
    float v = worldZ / m_worldSize + 0.5f;

    // 負の座標を含めてタイル状に繰り返す
    u -= std::floor(u);
    v -= std::floor(v);

    const uint32_t cells =
        m_gridResolution - 1;

    const float gridX = u * cells;
    const float gridZ = v * cells;

    const uint32_t x0 = std::min(
        static_cast<uint32_t>(gridX),
        cells - 1
    );

    const uint32_t z0 = std::min(
        static_cast<uint32_t>(gridZ),
        cells - 1
    );

    const float fx = gridX - x0;
    const float fz = gridZ - z0;

    // =========================
    // Surrounding Vertex Heights
    // =========================

    const auto getHeight =
        [this](uint32_t x, uint32_t z)
        {
            return m_vertices[
                static_cast<size_t>(z)
                    * m_gridResolution + x
            ].position.y;
        };

    const float h00 = getHeight(x0, z0);
    const float h10 = getHeight(x0 + 1, z0);
    const float h01 = getHeight(x0, z0 + 1);
    const float h11 = getHeight(x0 + 1, z0 + 1);

    // =========================
    // Triangle Interpolation
    // =========================

    // 描画メッシュと同じ三角形に合わせる
    if (fx + fz <= 1.0f)
    {
        outHeight =
            h00
            + fx * (h10 - h00)
            + fz * (h01 - h00);
    }
    else
    {
        outHeight =
            h11
            + (1.0f - fx) * (h01 - h11)
            + (1.0f - fz) * (h10 - h11);
    }

    return true;
}
