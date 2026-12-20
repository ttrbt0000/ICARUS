#pragma once

#include <d3d11.h>
#include <wrl/client.h>

#include <vector>
#include <string>

#include <SimpleMath.h>

#include <assimp/scene.h>

struct ModelVertex
{
    DirectX::XMFLOAT3 position;
    DirectX::XMFLOAT3 normal;
    DirectX::XMFLOAT2 uv;
};

struct ModelSubMesh
{
    UINT indexStart = 0;
    UINT indexCount = 0;
    UINT materialIndex = 0;
};

struct ModelMaterial
{
    DirectX::XMFLOAT4 diffuseColor =
        DirectX::XMFLOAT4(1, 1, 1, 1);

    bool useTexture = false;

    float metallic = 0.0f;

    float roughness = 0.5f;
};

class Model
{
public:

    Model() = default;
    ~Model() = default;

    void Draw(
        ID3D11DeviceContext* context,
        ID3D11Buffer* materialBuffer,
        ID3D11SamplerState* sampler
    );

    bool Load(
        ID3D11Device* device,
        const std::string& filePath,
        bool highestLODOnly = false,
        const std::string& overrideTexturePath = ""
    );


    bool CreateFromMesh(
        ID3D11Device* device,
        const std::vector<ModelVertex>& vertices,
        const std::vector<uint32_t>& indices,
        const DirectX::XMFLOAT4& diffuseColor
    );


    ID3D11Buffer* GetVertexBuffer() const
    {
        return m_vertexBuffer.Get();
    }

    ID3D11Buffer* GetIndexBuffer() const
    {
        return m_indexBuffer.Get();
    }

    ID3D11ShaderResourceView* GetTexture() const
    {
        return m_texture.Get();
    }

    const std::vector<ModelSubMesh>& GetSubMeshes() const
    {
        return m_subMeshes;
    }

    const std::vector<ModelMaterial>& GetMaterials() const
    {
        return m_materials;
    }

    DirectX::SimpleMath::Vector3 GetCenter() const
    {
        return m_center;
    }

    float GetRecommendedScale() const
    {
        return m_recommendedScale;
    }

    DirectX::SimpleMath::Vector3 GetSize() const
    {
        return m_size;
    }

private:

    void ProcessNode(
        aiNode* node,
        const aiScene* scene,
        std::vector<ModelVertex>& vertices,
        std::vector<unsigned int>& indices
    );

    // GPUへ送るバッファ
    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_vertexBuffer;

    Microsoft::WRL::ComPtr<ID3D11Buffer>
        m_indexBuffer;

    // Mesh情報
    std::vector<ModelSubMesh>
        m_subMeshes;

    // Material情報
    std::vector<ModelMaterial>
        m_materials;

    UINT m_indexCount = 0;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        m_texture;

    DirectX::SimpleMath::Vector3 m_center =
        DirectX::SimpleMath::Vector3::Zero;

    DirectX::SimpleMath::Vector3 m_size =
        DirectX::SimpleMath::Vector3::Zero;

    float m_recommendedScale = 1.0f;

    bool m_highestLODOnly = false;

    unsigned int m_highestLODMeshIndex = 0;
};