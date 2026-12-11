#include "ModelLoader.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <iostream>
#include <unordered_map>

namespace {

static glm::mat4 ai_to_glm_matrix(const aiMatrix4x4& from) {
    glm::mat4 to;
    to[0][0] = from.a1; to[1][0] = from.a2; to[2][0] = from.a3; to[3][0] = from.a4;
    to[0][1] = from.b1; to[1][1] = from.b2; to[2][1] = from.b3; to[3][1] = from.b4;
    to[0][2] = from.c1; to[1][2] = from.c2; to[2][2] = from.c3; to[3][2] = from.c4;
    to[0][3] = from.d1; to[1][3] = from.d2; to[2][3] = from.d3; to[3][3] = from.d4;
    return to;
}

static void BuildSkeletonHierarchy(const aiNode* src, SkeletonNode& dst) {
    dst.name = src->mName.C_Str();
    dst.localTransform = ai_to_glm_matrix(src->mTransformation);
    dst.children.resize(src->mNumChildren);
    for (unsigned int i = 0; i < src->mNumChildren; ++i) {
        BuildSkeletonHierarchy(src->mChildren[i], dst.children[i]);
    }
}

static std::vector<std::shared_ptr<AnimationClip>> ExtractAnimations(const aiScene* scene) {
    std::vector<std::shared_ptr<AnimationClip>> clips;
    if (!scene || scene->mNumAnimations == 0) return clips;

    clips.reserve(scene->mNumAnimations);
    for (unsigned int a = 0; a < scene->mNumAnimations; ++a) {
        const aiAnimation* aiAnim = scene->mAnimations[a];
        auto clip = std::make_shared<AnimationClip>();
        clip->name = aiAnim->mName.C_Str();
        if (clip->name.empty()) {
            clip->name = "Anim_" + std::to_string(a);
        }
        clip->durationTicks = static_cast<float>(aiAnim->mDuration);
        clip->ticksPerSecond = (aiAnim->mTicksPerSecond > 0.0)
            ? static_cast<float>(aiAnim->mTicksPerSecond)
            : 25.0f;

        for (unsigned int c = 0; c < aiAnim->mNumChannels; ++c) {
            const aiNodeAnim* ch = aiAnim->mChannels[c];
            BoneChannel channel;
            channel.boneName = ch->mNodeName.C_Str();

            channel.positions.reserve(ch->mNumPositionKeys);
            for (unsigned int i = 0; i < ch->mNumPositionKeys; ++i) {
                const auto& k = ch->mPositionKeys[i];
                channel.positions.push_back({
                    glm::vec3(k.mValue.x, k.mValue.y, k.mValue.z),
                    static_cast<float>(k.mTime)
                });
            }

            channel.rotations.reserve(ch->mNumRotationKeys);
            for (unsigned int i = 0; i < ch->mNumRotationKeys; ++i) {
                const auto& k = ch->mRotationKeys[i];
                channel.rotations.push_back({
                    glm::quat(k.mValue.w, k.mValue.x, k.mValue.y, k.mValue.z),
                    static_cast<float>(k.mTime)
                });
            }

            channel.scales.reserve(ch->mNumScalingKeys);
            for (unsigned int i = 0; i < ch->mNumScalingKeys; ++i) {
                const auto& k = ch->mScalingKeys[i];
                channel.scales.push_back({
                    glm::vec3(k.mValue.x, k.mValue.y, k.mValue.z),
                    static_cast<float>(k.mTime)
                });
            }

            clip->channels[channel.boneName] = std::move(channel);
        }

        if (clip->IsValid()) {
            clips.push_back(std::move(clip));
        }
    }
    return clips;
}

static void ProcessNode(
    const aiNode* node,
    const glm::mat4& parentTransform,
    ModelData& model,
    const aiScene* scene
) {
    glm::mat4 localTransform = ai_to_glm_matrix(node->mTransformation);
    glm::mat4 currentTransform = parentTransform * localTransform;

    for (unsigned int i = 0; i < node->mNumMeshes; ++i) {
        unsigned int meshIdx = node->mMeshes[i];
        if (meshIdx < model.meshes.size()) {
            ModelPart part;
            part.name = node->mName.C_Str();
            if (part.name.empty()) {
                part.name = "Part_" + std::to_string(model.parts.size());
            }
            part.mesh = model.meshes[meshIdx];
            part.meshIndex = static_cast<int>(meshIdx);
            part.transform = currentTransform;

            unsigned int matIdx = scene->mMeshes[meshIdx]->mMaterialIndex;
            if (matIdx < model.materials.size()) {
                part.material = model.materials[matIdx];
                part.materialIndex = static_cast<int>(matIdx);
            }

            model.parts.push_back(std::move(part));
        }
    }

    for (unsigned int c = 0; c < node->mNumChildren; ++c) {
        ProcessNode(node->mChildren[c], currentTransform, model, scene);
    }
}

}

std::string ModelLoader::GetDirectory(const std::string& filepath) {
    size_t lastSlash = filepath.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        return filepath.substr(0, lastSlash + 1);
    }
    return "";
}

std::string ModelLoader::GetFilename(const std::string& filepath) {
    size_t lastSlash = filepath.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        return filepath.substr(lastSlash + 1);
    }
    return filepath;
}

ModelData ModelLoader::Load(const std::string& filepath, ModelLoaderFlags flags) {
    ModelData model;
    Load(filepath, model, flags);
    return model;
}

bool ModelLoader::Load(const std::string& filepath, ModelData& outModel, ModelLoaderFlags flags) {
    outModel = ModelData();
    outModel.filepath = filepath;
    outModel.directory = GetDirectory(filepath);
    outModel.name = GetFilename(filepath);

    Assimp::Importer importer;
    unsigned int aiFlags = static_cast<unsigned int>(flags);

    const aiScene* scene = importer.ReadFile(filepath, aiFlags);
    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
        std::cerr << "ERROR::MODEL_LOADER::ASSIMP_IMPORT_FAILED: " << importer.GetErrorString()
                  << " (" << filepath << ")" << std::endl;
        return false;
    }

    std::unordered_map<std::string, std::shared_ptr<Texture>> textureCache;

    // 1. Load all materials
    outModel.materials.reserve(scene->mNumMaterials);
    for (unsigned int m = 0; m < scene->mNumMaterials; ++m) {
        outModel.materials.push_back(LoadAssimpMaterial(scene, scene->mMaterials[m], outModel.directory, textureCache));
    }

    // 2. Load all meshes (and collect skeleton bones if rigged)
    auto skeleton = std::make_shared<SkeletonData>();
    if (scene->mRootNode) {
        BuildSkeletonHierarchy(scene->mRootNode, skeleton->rootNode);
        skeleton->globalInverseTransform = glm::inverse(skeleton->rootNode.localTransform);
    }

    outModel.meshes.reserve(scene->mNumMeshes);
    for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
        outModel.meshes.push_back(LoadAssimpMesh(scene->mMeshes[m], skeleton.get()));
    }

    if (skeleton->IsValid()) {
        outModel.skeleton = skeleton;
    }

    // Extract any embedded animations
    outModel.animations = ExtractAnimations(scene);

    // 3. Process node hierarchy into parts
    if (scene->mRootNode) {
        ProcessNode(scene->mRootNode, glm::mat4(1.0f), outModel, scene);
    }

    // Fallback if no parts were linked by nodes
    if (outModel.parts.empty()) {
        for (size_t i = 0; i < outModel.meshes.size(); ++i) {
            ModelPart part;
            part.name = "Mesh_" + std::to_string(i);
            part.mesh = outModel.meshes[i];
            part.meshIndex = static_cast<int>(i);
            unsigned int matIdx = scene->mMeshes[i]->mMaterialIndex;
            if (matIdx < outModel.materials.size()) {
                part.material = outModel.materials[matIdx];
                part.materialIndex = static_cast<int>(matIdx);
            }
            part.transform = glm::mat4(1.0f);
            outModel.parts.push_back(std::move(part));
        }
    }

    // 4. Collect all loaded unique textures
    for (auto& [path, tex] : textureCache) {
        if (tex) {
            outModel.textures.push_back(tex);
        }
    }

    return outModel.IsValid();
}

std::vector<std::shared_ptr<AnimationClip>> ModelLoader::LoadAnimations(const std::string& filepath) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(filepath, aiProcess_Triangulate);
    if (!scene || !scene->mRootNode) {
        std::cerr << "ERROR::MODEL_LOADER::ANIMATION_LOAD_FAILED: " << importer.GetErrorString()
                  << " (" << filepath << ")" << std::endl;
        return {};
    }
    return ExtractAnimations(scene);
}
