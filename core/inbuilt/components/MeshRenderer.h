#pragma once

#include <memory>
#include <vector>
#include <utility>
#include <cstddef>

#include "core/rendering/buffers/VAO.h"
#include "core/rendering/buffers/VBO.h"
#include "core/rendering/buffers/EBO.h"
#include "core/rendering/mesh/Mesh.h"
#include "core/rendering/shader/Shader.h"
#include "core/rendering/material/WorldspaceMaterial.h"

struct MeshRenderer
{
public:
    std::unique_ptr<Mesh> mesh;
    std::shared_ptr<WorldspaceMaterial> material;
    std::shared_ptr<std::vector<glm::mat4>> boneMatrices;

    MeshRenderer(std::unique_ptr<Mesh> mesh, std::shared_ptr<WorldspaceMaterial> material = nullptr)
        : mesh(std::move(mesh)), material(std::move(material))
    {
        InitializeBuffers();
    }

    MeshRenderer(const MeshRenderer&) = delete;
    MeshRenderer& operator=(const MeshRenderer&) = delete;

    MeshRenderer(MeshRenderer&& other) noexcept
        : mesh(std::move(other.mesh)),
          material(std::move(other.material)),
          boneMatrices(std::move(other.boneMatrices)),
          vao(std::move(other.vao)),
          posVBO(std::move(other.posVBO)),
          triangleEBO(std::move(other.triangleEBO)),
          normalVBO(std::move(other.normalVBO)),
          colorVBO(std::move(other.colorVBO)),
          uvVBO(std::move(other.uvVBO)),
          tangentVBO(std::move(other.tangentVBO)),
          boneIdVBO(std::move(other.boneIdVBO)),
          boneWeightVBO(std::move(other.boneWeightVBO)),
          indicesCount(other.indicesCount)
    {
        other.indicesCount = 0;
    }

    MeshRenderer& operator=(MeshRenderer&& other) noexcept
    {
        if (this != &other)
        {
            CleanupBuffers();

            mesh = std::move(other.mesh);
            material = std::move(other.material);
            boneMatrices = std::move(other.boneMatrices);
            vao = std::move(other.vao);
            posVBO = std::move(other.posVBO);
            triangleEBO = std::move(other.triangleEBO);
            normalVBO = std::move(other.normalVBO);
            colorVBO = std::move(other.colorVBO);
            uvVBO = std::move(other.uvVBO);
            tangentVBO = std::move(other.tangentVBO);
            boneIdVBO = std::move(other.boneIdVBO);
            boneWeightVBO = std::move(other.boneWeightVBO);
            indicesCount = other.indicesCount;

            other.indicesCount = 0;
        }
        return *this;
    }

    ~MeshRenderer() { CleanupBuffers(); }

    void Draw(
        const Transform* transform,
        const Transform* cameraTransform,
        const glm::mat4& viewProj,
        const std::vector<Light*>& lights
    ) const;

    void DrawGeometry() const;

private:
    mutable VAO vao;
    mutable VBO posVBO;
    mutable EBO triangleEBO;
    mutable VBO normalVBO;
    mutable VBO colorVBO;
    mutable VBO uvVBO;
    mutable VBO tangentVBO;
    mutable VBO boneIdVBO;
    mutable VBO boneWeightVBO;

    mutable size_t indicesCount = 0;

    void InitializeBuffers() const;
    void CleanupBuffers() const;
    bool CheckMeshValidity() const;
};
