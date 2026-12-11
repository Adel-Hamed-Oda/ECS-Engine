#include "ModelLoader.h"

#include <assimp/mesh.h>
#include <algorithm>
#include <string>

namespace {

glm::mat4 AiToGlmMat4(const aiMatrix4x4& from) {
    glm::mat4 to;
    to[0][0] = from.a1; to[1][0] = from.a2; to[2][0] = from.a3; to[3][0] = from.a4;
    to[0][1] = from.b1; to[1][1] = from.b2; to[2][1] = from.b3; to[3][1] = from.b4;
    to[0][2] = from.c1; to[1][2] = from.c2; to[2][2] = from.c3; to[3][2] = from.c4;
    to[0][3] = from.d1; to[1][3] = from.d2; to[2][3] = from.d3; to[3][3] = from.d4;
    return to;
}

void AddBoneWeight(glm::ivec4& ids, glm::vec4& weights, int boneId, float weight) {
    for (int i = 0; i < 4; ++i) {
        if (ids[i] < 0) {
            ids[i] = boneId;
            weights[i] = weight;
            return;
        }
    }
    int minIdx = 0;
    for (int i = 1; i < 4; ++i) {
        if (weights[i] < weights[minIdx]) minIdx = i;
    }
    if (weight > weights[minIdx]) {
        ids[minIdx] = boneId;
        weights[minIdx] = weight;
    }
}

} // namespace

std::shared_ptr<Mesh> ModelLoader::LoadAssimpMesh(const aiMesh* aiM, SkeletonData* skeleton) {
    auto mesh = std::make_shared<Mesh>();
    mesh->vertices.reserve(aiM->mNumVertices);
    mesh->normals.reserve(aiM->mNumVertices);
    mesh->uvs.reserve(aiM->mNumVertices);
    mesh->colors.reserve(aiM->mNumVertices);
    mesh->tangents.reserve(aiM->mNumVertices);

    const bool hasNormals = aiM->HasNormals();
    const bool hasUVs = aiM->HasTextureCoords(0);
    const bool hasTangents = aiM->HasTangentsAndBitangents();

    // Ignore uninitialized all-black vertex color layers (common in FBX exports) so they don't zero out baseColor textures
    bool hasValidColors = false;
    if (aiM->HasVertexColors(0)) {
        for (unsigned int v = 0; v < aiM->mNumVertices; ++v) {
            const aiColor4D& c = aiM->mColors[0][v];
            if ((c.r + c.g + c.b) > 0.001f) {
                hasValidColors = true;
                break;
            }
        }
    }

    for (unsigned int v = 0; v < aiM->mNumVertices; ++v) {
        mesh->vertices.emplace_back(aiM->mVertices[v].x, aiM->mVertices[v].y, aiM->mVertices[v].z);

        if (hasNormals) {
            mesh->normals.emplace_back(aiM->mNormals[v].x, aiM->mNormals[v].y, aiM->mNormals[v].z);
        } else {
            mesh->normals.emplace_back(0.0f, 1.0f, 0.0f);
        }

        if (hasUVs) {
            mesh->uvs.emplace_back(aiM->mTextureCoords[0][v].x, aiM->mTextureCoords[0][v].y);
        } else {
            mesh->uvs.emplace_back(0.0f, 0.0f);
        }

        if (hasValidColors) {
            mesh->colors.emplace_back(aiM->mColors[0][v].r, aiM->mColors[0][v].g, aiM->mColors[0][v].b, aiM->mColors[0][v].a);
        } else {
            mesh->colors.emplace_back(1.0f, 1.0f, 1.0f, 1.0f);
        }

        if (hasTangents) {
            mesh->tangents.emplace_back(aiM->mTangents[v].x, aiM->mTangents[v].y, aiM->mTangents[v].z);
        } else {
            mesh->tangents.emplace_back(0.0f, 0.0f, 0.0f);
        }
    }

    for (unsigned int f = 0; f < aiM->mNumFaces; ++f) {
        const aiFace& face = aiM->mFaces[f];
        for (unsigned int i = 0; i < face.mNumIndices; ++i) {
            mesh->triangles.push_back(face.mIndices[i]);
        }
    }

    // Extract skeletal bone IDs and vertex weights if present
    if (skeleton && aiM->HasBones()) {
        mesh->boneIds.assign(aiM->mNumVertices, glm::ivec4(-1));
        mesh->boneWeights.assign(aiM->mNumVertices, glm::vec4(0.0f));

        for (unsigned int b = 0; b < aiM->mNumBones; ++b) {
            const aiBone* bone = aiM->mBones[b];
            const std::string boneName = bone->mName.C_Str();
            int boneId = -1;

            auto it = skeleton->boneMap.find(boneName);
            if (it == skeleton->boneMap.end()) {
                if (skeleton->boneCount < MAX_SKELETON_BONES) {
                    boneId = skeleton->boneCount++;
                    BoneInfo info;
                    info.id = boneId;
                    info.offsetMatrix = AiToGlmMat4(bone->mOffsetMatrix);
                    skeleton->boneMap.emplace(boneName, info);
                }
            } else {
                boneId = it->second.id;
            }

            if (boneId < 0) continue;

            for (unsigned int w = 0; w < bone->mNumWeights; ++w) {
                const unsigned int vertexId = bone->mWeights[w].mVertexId;
                const float weight = bone->mWeights[w].mWeight;
                if (vertexId < aiM->mNumVertices && weight > 0.0f) {
                    AddBoneWeight(mesh->boneIds[vertexId], mesh->boneWeights[vertexId], boneId, weight);
                }
            }
        }

        // Normalize bone weights per vertex
        for (size_t v = 0; v < mesh->boneWeights.size(); ++v) {
            const float sum = mesh->boneWeights[v].x + mesh->boneWeights[v].y +
                              mesh->boneWeights[v].z + mesh->boneWeights[v].w;
            if (sum > 1e-5f) {
                mesh->boneWeights[v] /= sum;
            }
        }
    }

    return mesh;
}

std::vector<std::shared_ptr<Mesh>> ModelLoader::LoadMeshes(const std::string& filepath, ModelLoaderFlags flags) {
    ModelData model = Load(filepath, flags);
    return model.meshes;
}
