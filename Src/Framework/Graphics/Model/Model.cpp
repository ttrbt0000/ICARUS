#include "pch.h"
#include "Model.h"
#include "ModelRenderer.h"

#include <filesystem>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>

#include <WICTextureLoader.h>


void Model::Draw(
    ID3D11DeviceContext* context,
    ID3D11Buffer* materialBuffer,
    ID3D11SamplerState* sampler
)
{
    if (!context || !materialBuffer)
    {
        return;
    }

    UINT stride = sizeof(ModelVertex);
    UINT offset = 0;

    ID3D11Buffer* vb =
        m_vertexBuffer.Get();

    context->IASetVertexBuffers(
        0,
        1,
        &vb,
        &stride,
        &offset
    );

    context->IASetIndexBuffer(
        m_indexBuffer.Get(),
        DXGI_FORMAT_R32_UINT,
        0
    );

    context->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );

    // Model自身のTextureをセット
    ID3D11ShaderResourceView* srv =
        m_texture.Get();

    context->PSSetShaderResources(
        0,
        1,
        &srv
    );

    context->PSSetSamplers(
        0,
        1,
        &sampler
    );

    for (const auto& subMesh : m_subMeshes)
    {
        const auto& material =
            m_materials[subMesh.materialIndex];

        MaterialBuffer materialData{};

        materialData.diffuseColor =
            material.diffuseColor;

        materialData.useTexture =
            material.useTexture ? 1 : 0;

        context->UpdateSubresource(
            materialBuffer,
            0,
            nullptr,
            &materialData,
            0,
            0
        );

        context->PSSetConstantBuffers(
            1,
            1,
            &materialBuffer
        );

        context->DrawIndexed(
            subMesh.indexCount,
            subMesh.indexStart,
            0
        );
    }
}

bool Model::Load(
    ID3D11Device* device,
    const std::string& filePath,
    bool highestLODOnly,
    const std::string& overrideTexturePath
)
{
    m_highestLODOnly =
        highestLODOnly;

    m_highestLODMeshIndex = 0;

    OutputDebugStringA(
        "\n========================================\n"
    );

    OutputDebugStringA(
        ("MODEL LOAD START: "
            + filePath
            + "\n").c_str()
    );

    OutputDebugStringA(
        "========================================\n"
    );

    Assimp::Importer importer;

    const aiScene* scene =
        importer.ReadFile(
            filePath,
            aiProcess_Triangulate |
            aiProcess_ConvertToLeftHanded |
            aiProcess_PreTransformVertices
        );


    // 先にnull確認
    if (!scene)
    {
        OutputDebugStringA(
            "Assimp Model Load Failed!\n"
        );

        return false;
    }

    if (m_highestLODOnly &&
        scene->mNumMeshes > 0)
    {
        unsigned int maxFaces = 0;

        for (unsigned int i = 0;
            i < scene->mNumMeshes;
            ++i)
        {
            aiMesh* mesh =
                scene->mMeshes[i];

            if (mesh->mNumFaces >
                maxFaces)
            {
                maxFaces =
                    mesh->mNumFaces;

                m_highestLODMeshIndex =
                    i;
            }
        }

        OutputDebugStringA(
            ("Selected Highest LOD Mesh: "
                + std::to_string(
                    m_highestLODMeshIndex
                )
                + " / Faces: "
                + std::to_string(
                    maxFaces
                )
                + "\n").c_str()
        );
    }

    std::vector<ModelVertex> vertices;
    std::vector<unsigned int> indices;

    m_subMeshes.clear();

    m_materials.clear();

    for (unsigned int i = 0;
        i < scene->mNumMaterials;
        ++i)
    {
        aiMaterial* material =
            scene->mMaterials[i];

        ModelMaterial data{};

        // デフォルト色
        data.diffuseColor =
            DirectX::XMFLOAT4(
                0.7f,
                0.7f,
                0.7f,
                1.0f
            );

        // Diffuse Color
        aiColor4D color;

        if (aiGetMaterialColor(
            material,
            AI_MATKEY_COLOR_DIFFUSE,
            &color
        ) == AI_SUCCESS)
        {
            data.diffuseColor =
                DirectX::XMFLOAT4(
                    color.r,
                    color.g,
                    color.b,
                    color.a
                );
        }

        // Diffuse Textureがあるか
        data.useTexture =
            material->GetTextureCount(
                aiTextureType_DIFFUSE
            ) > 0;

        m_materials.push_back(data);

        aiString materialName;

        if (material->Get(
            AI_MATKEY_NAME,
            materialName
        ) == AI_SUCCESS)
        {
            std::string text =
                "Material Name: "
                + std::string(
                    materialName.C_Str()
                )
                + "\n";

            OutputDebugStringA(
                text.c_str()
            );
        }
    }

    // =============================
    // Highest LODのMaterialに
    // Textureを使用させる
    // =============================

    if (m_highestLODOnly &&
        !overrideTexturePath.empty() &&
        m_highestLODMeshIndex < scene->mNumMeshes)
    {
        aiMesh* selectedMesh =
            scene->mMeshes[
                m_highestLODMeshIndex
            ];

        unsigned int materialIndex =
            selectedMesh->mMaterialIndex;

        if (materialIndex <
            m_materials.size())
        {
            m_materials[
                materialIndex
            ].useTexture = true;
        }
    }

    std::string materialText =
        "Model Materials: "
        + std::to_string(m_materials.size())
        + "\n";

    OutputDebugStringA(
        materialText.c_str()
    );

    for (unsigned int i = 0;
        i < m_materials.size();
        ++i)
    {
        const auto& mat =
            m_materials[i];

        std::string text =
            "Model Material[" +
            std::to_string(i) +
            "] UseTexture: " +
            std::to_string(mat.useTexture) +
            "\n";

        OutputDebugStringA(text.c_str());
    }

    ProcessNode(
        scene->mRootNode,
        scene,
        vertices,
        indices
    );

    DirectX::SimpleMath::Vector3 minPos(
        FLT_MAX,
        FLT_MAX,
        FLT_MAX
    );

    DirectX::SimpleMath::Vector3 maxPos(
        -FLT_MAX,
        -FLT_MAX,
        -FLT_MAX
    );

    for (const auto& vertex : vertices)
    {
        minPos.x = std::min(minPos.x, vertex.position.x);
        minPos.y = std::min(minPos.y, vertex.position.y);
        minPos.z = std::min(minPos.z, vertex.position.z);

        maxPos.x = std::max(maxPos.x, vertex.position.x);
        maxPos.y = std::max(maxPos.y, vertex.position.y);
        maxPos.z = std::max(maxPos.z, vertex.position.z);
    }

    m_center =
        (minPos + maxPos) * 0.5f;

    m_size =
        maxPos - minPos;

    DirectX::SimpleMath::Vector3 size =
        m_size;

    std::string sizeText =
        "Model Size: "
        + std::to_string(size.x) + ", "
        + std::to_string(size.y) + ", "
        + std::to_string(size.z) + "\n";

    OutputDebugStringA(sizeText.c_str());

    float maxSize =
        std::max(
            size.x,
            std::max(size.y, size.z)
        );

    if (maxSize > 0.0f)
    {
        m_recommendedScale =
            5.0f / maxSize;
    }
    else
    {
        m_recommendedScale = 1.0f;
    }

    std::string info =
        "Model Center: "
        + std::to_string(m_center.x) + ", "
        + std::to_string(m_center.y) + ", "
        + std::to_string(m_center.z) + "\n"
        +
        "Recommended Scale: "
        + std::to_string(m_recommendedScale)
        + "\n";

    OutputDebugStringA(info.c_str());

    m_indexCount =
        static_cast<UINT>(indices.size());


    // -------------------------
    // VertexBuffer
    // -------------------------

    D3D11_BUFFER_DESC vbDesc{};
    vbDesc.Usage = D3D11_USAGE_DEFAULT;

    vbDesc.ByteWidth =
        static_cast<UINT>(
            sizeof(ModelVertex)
            * vertices.size()
            );

    vbDesc.BindFlags =
        D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vbData{};
    vbData.pSysMem = vertices.data();

    HRESULT hr = device->CreateBuffer(
        &vbDesc,
        &vbData,
        m_vertexBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }


    // -------------------------
    // IndexBuffer
    // -------------------------

    D3D11_BUFFER_DESC ibDesc{};
    ibDesc.Usage = D3D11_USAGE_DEFAULT;

    ibDesc.ByteWidth =
        static_cast<UINT>(
            sizeof(unsigned int)
            * indices.size()
            );

    ibDesc.BindFlags =
        D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ibData{};
    ibData.pSysMem = indices.data();

    hr = device->CreateBuffer(
        &ibDesc,
        &ibData,
        m_indexBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    OutputDebugStringA(
        "Model VertexBuffer Create Success!\n"
    );

    OutputDebugStringA(
        "Model IndexBuffer Create Success!\n"
    );

    std::filesystem::path modelPath(filePath);

    // FBXが置かれているフォルダ
    std::filesystem::path modelDirectory =
        modelPath.parent_path();

    // =============================
    // Texture Path決定
    // =============================

    std::filesystem::path finalTexturePath;


    // -----------------------------
    // 1. 外部指定Textureを最優先
    // -----------------------------

    if (!overrideTexturePath.empty())
    {
        finalTexturePath =
            std::filesystem::path(
                overrideTexturePath
            );

        OutputDebugStringA(
            "Using Override Texture.\n"
        );
    }


    // -----------------------------
    // 2. 指定がなければFBXから探す
    // -----------------------------

    else
    {
        for (unsigned int i = 0;
            i < scene->mNumMaterials;
            ++i)
        {
            aiMaterial* material =
                scene->mMaterials[i];

            if (material->GetTextureCount(
                aiTextureType_DIFFUSE
            ) == 0)
            {
                continue;
            }

            aiString texturePath;

            if (material->GetTexture(
                aiTextureType_DIFFUSE,
                0,
                &texturePath
            ) != AI_SUCCESS)
            {
                continue;
            }

            std::string originalTexturePath =
                texturePath.C_Str();

            // "." や空文字は無効
            if (originalTexturePath.empty() ||
                originalTexturePath == ".")
            {
                continue;
            }

            std::filesystem::path originalPath(
                originalTexturePath
            );

            finalTexturePath =
                modelDirectory
                / originalPath.filename();

            break;
        }
    }


    // =============================
    // Texture Load
    // =============================

    if (!finalTexturePath.empty())
    {
        std::wstring texturePathW =
            finalTexturePath.wstring();

        HRESULT hrTexture =
            DirectX::CreateWICTextureFromFileEx(
                device,
                texturePathW.c_str(),
                0,
                D3D11_USAGE_DEFAULT,
                D3D11_BIND_SHADER_RESOURCE,
                0,
                0,
                DirectX::WIC_LOADER_FORCE_SRGB,
                nullptr,
                m_texture.GetAddressOf()
            );

        if (FAILED(hrTexture))
        {
            OutputDebugStringA(
                "Model Texture Load Failed!\n"
            );

            return false;
        }

        OutputDebugStringA(
            ("Model Texture Load Success: "
                + finalTexturePath.string()
                + "\n").c_str()
        );
    }
    else
    {
        OutputDebugStringA(
            "Model has no valid texture.\n"
        );
    }
    OutputDebugStringA(
        "========================================\n"
    );

    OutputDebugStringA(
        ("MODEL LOAD END: "
            + filePath
            + "\n").c_str()
    );

    OutputDebugStringA(
        "========================================\n\n"
    );

    return true;
}


bool Model::CreateFromMesh(
    ID3D11Device* device,
    const std::vector<ModelVertex>& vertices,
    const std::vector<uint32_t>& indices,
    const DirectX::XMFLOAT4& diffuseColor
)
{
    if (!device ||
        vertices.empty() ||
        indices.empty())
    {
        return false;
    }

    // =========================
    // Vertex Buffer
    // =========================

    D3D11_BUFFER_DESC vbDesc{};

    vbDesc.Usage = D3D11_USAGE_DEFAULT;

    vbDesc.ByteWidth = static_cast<UINT>(
        sizeof(ModelVertex) * vertices.size()
        );

    vbDesc.BindFlags =
        D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vbData{};
    vbData.pSysMem = vertices.data();

    Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer;

    HRESULT hr = device->CreateBuffer(
        &vbDesc,
        &vbData,
        vertexBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Model] Mesh VertexBuffer Failed!\n"
        );
        return false;
    }

    // =========================
    // Index Buffer
    // =========================

    D3D11_BUFFER_DESC ibDesc{};

    ibDesc.Usage = D3D11_USAGE_DEFAULT;

    ibDesc.ByteWidth = static_cast<UINT>(
        sizeof(uint32_t) * indices.size()
        );

    ibDesc.BindFlags =
        D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ibData{};
    ibData.pSysMem = indices.data();

    Microsoft::WRL::ComPtr<ID3D11Buffer> indexBuffer;

    hr = device->CreateBuffer(
        &ibDesc,
        &ibData,
        indexBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringA(
            "[Model] Mesh IndexBuffer Failed!\n"
        );
        return false;
    }

    // バッファ生成成功後に保持
    m_vertexBuffer = vertexBuffer;
    m_indexBuffer = indexBuffer;

    m_indexCount =
        static_cast<UINT>(indices.size());

    // =========================
    // Material
    // =========================

    m_subMeshes.clear();
    m_materials.clear();
    m_texture.Reset();

    ModelMaterial material{};
    material.diffuseColor = diffuseColor;
    material.useTexture = false;

    m_materials.push_back(material);

    ModelSubMesh subMesh{};
    subMesh.indexStart = 0;
    subMesh.indexCount = m_indexCount;
    subMesh.materialIndex = 0;

    m_subMeshes.push_back(subMesh);

    // 生成メッシュは入力座標をそのまま使用
    m_center =
        DirectX::SimpleMath::Vector3::Zero;

    m_recommendedScale = 1.0f;

    OutputDebugStringA(
        "[Model] Procedural Mesh Created!\n"
    );

    return true;
}


void Model::ProcessNode(
    aiNode* node,
    const aiScene* scene,
    std::vector<ModelVertex>& vertices,
    std::vector<unsigned int>& indices
)
{
    // このNodeが持っているMeshを処理
    for (unsigned int meshIndex = 0;
        meshIndex < node->mNumMeshes;
        ++meshIndex)
    {
        unsigned int sceneMeshIndex =
            node->mMeshes[meshIndex];

        aiMesh* mesh =
            scene->mMeshes[sceneMeshIndex];

        if (m_highestLODOnly &&
            sceneMeshIndex !=
            m_highestLODMeshIndex)
        {
            continue;
        }

        unsigned int vertexOffset =
            static_cast<unsigned int>(vertices.size());

        UINT indexStart =
            static_cast<UINT>(indices.size());

        // -------------------------
        // 頂点
        // -------------------------
        for (unsigned int i = 0;
            i < mesh->mNumVertices;
            ++i)
        {
            ModelVertex vertex{};

            // Position
            vertex.position.x =
                mesh->mVertices[i].x;

            vertex.position.y =
                mesh->mVertices[i].y;

            vertex.position.z =
                mesh->mVertices[i].z;

            // Normal
            if (mesh->HasNormals())
            {
                aiVector3D normal =
                    mesh->mNormals[i];

                normal.Normalize();

                vertex.normal.x = normal.x;
                vertex.normal.y = normal.y;
                vertex.normal.z = normal.z;
            }
            else
            {
                vertex.normal =
                    DirectX::XMFLOAT3(
                        0.0f,
                        1.0f,
                        0.0f
                    );
            }

            // UV
            if (mesh->HasTextureCoords(0))
            {
                vertex.uv.x =
                    mesh->mTextureCoords[0][i].x;

                vertex.uv.y =
                    mesh->mTextureCoords[0][i].y;
            }
            else
            {
                vertex.uv =
                    DirectX::XMFLOAT2(
                        0.0f,
                        0.0f
                    );
            }

            vertices.push_back(vertex);
        }

        // -------------------------
        // Index
        // -------------------------
        for (unsigned int i = 0;
            i < mesh->mNumFaces;
            ++i)
        {
            const aiFace& face =
                mesh->mFaces[i];

            for (unsigned int j = 0;
                j < face.mNumIndices;
                ++j)
            {
                indices.push_back(
                    face.mIndices[j]
                    + vertexOffset
                );
            }
        }

        // -------------------------
        // SubMesh情報を保存
        // -------------------------
        UINT indexCount =
            static_cast<UINT>(indices.size())
            - indexStart;

        ModelSubMesh subMesh;

        subMesh.indexStart = indexStart;
        subMesh.indexCount = indexCount;
        subMesh.materialIndex =
            mesh->mMaterialIndex;

        m_subMeshes.push_back(subMesh);
    }

    // -------------------------
    // 子Nodeも再帰的に処理
    // -------------------------
    for (unsigned int i = 0;
        i < node->mNumChildren;
        ++i)
    {
        ProcessNode(
            node->mChildren[i],
            scene,
            vertices,
            indices
        );
    }
}