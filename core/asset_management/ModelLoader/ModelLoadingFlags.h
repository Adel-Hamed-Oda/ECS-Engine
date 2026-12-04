#pragma once

#include <assimp/postprocess.h>

// flags to change certain stuff when loading a model
enum class ModelLoaderFlags : unsigned int {
    None                  = 0,
    Triangulate           = aiProcess_Triangulate,
    GenSmoothNormals      = aiProcess_GenSmoothNormals,
    GenNormals            = aiProcess_GenNormals,
    FlipUVs               = aiProcess_FlipUVs,
    CalcTangentSpace      = aiProcess_CalcTangentSpace,
    JoinIdenticalVertices = aiProcess_JoinIdenticalVertices,
    OptimizeMeshes        = aiProcess_OptimizeMeshes,
    OptimizeGraph         = aiProcess_OptimizeGraph,
    Default               = aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace | aiProcess_JoinIdenticalVertices
};

// oring between the 2 flags to combine two flags into one
constexpr inline ModelLoaderFlags operator|(ModelLoaderFlags a, ModelLoaderFlags b) {
    return static_cast<ModelLoaderFlags>(static_cast<unsigned int>(a) | static_cast<unsigned int>(b));
}

// anding between the 2 flags to check if a flag is set
constexpr inline bool operator&(ModelLoaderFlags a, ModelLoaderFlags b) {
    return (static_cast<unsigned int>(a) & static_cast<unsigned int>(b)) != 0;
}