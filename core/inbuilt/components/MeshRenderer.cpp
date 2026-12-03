#include "core/inbuilt/components/MeshRenderer.h"

#include <glad/gl.h>
#include "core/inbuilt/components/Transform.h"

void MeshRenderer::Draw(
    const Transform* transform,
    const Transform* cameraTransform,
    const glm::mat4& viewProj,
    const std::vector<Light*>& lights
) const
{
    if (!posVBO.IsValid() && CheckMeshValidity())
    {
        InitializeBuffers();
    }
    if (!vao.IsValid() || !posVBO.IsValid()) return;

    if (material)
    {
        material->ApplyMaterial(transform, cameraTransform, viewProj, lights);
    }

    DrawGeometry();
}

void MeshRenderer::DrawGeometry() const
{
    if (!posVBO.IsValid() && CheckMeshValidity())
    {
        InitializeBuffers();
    }
    if (!vao.IsValid() || !posVBO.IsValid() || indicesCount == 0) return;

    vao.Bind();

    glDrawElements(
        GL_TRIANGLES,
        static_cast<GLsizei>(indicesCount),
        GL_UNSIGNED_INT,
        nullptr
    );

    VAO::Unbind();
}

void MeshRenderer::InitializeBuffers() const
{
    if (!CheckMeshValidity())
    {
        CleanupBuffers();
        return;
    }

    indicesCount = mesh->triangles.size();

    if (!vao.IsValid()) vao.Create();
    vao.Bind();

    posVBO = VBO(mesh->vertices);
    vao.LinkAttrib(posVBO, 0, 3, GL_FLOAT, sizeof(glm::vec3), nullptr);

    triangleEBO = EBO(mesh->triangles);
    vao.LinkEBO(triangleEBO);

    normalVBO = VBO(mesh->normals);
    vao.LinkAttrib(normalVBO, 1, 3, GL_FLOAT, sizeof(glm::vec3), nullptr);

    colorVBO = VBO(mesh->colors);
    vao.LinkAttrib(colorVBO, 2, 4, GL_FLOAT, sizeof(glm::vec4), nullptr);

    uvVBO = VBO(mesh->uvs);
    vao.LinkAttrib(uvVBO, 3, 2, GL_FLOAT, sizeof(glm::vec2), nullptr);

    tangentVBO = VBO(mesh->tangents);
    vao.LinkAttrib(tangentVBO, 4, 3, GL_FLOAT, sizeof(glm::vec3), nullptr);

    // Unbind VAO before unbinding EBO so the VAO preserves its EBO binding
    VAO::Unbind();
    VBO::Unbind();
    EBO::Unbind();
}

void MeshRenderer::CleanupBuffers() const
{
    triangleEBO.Delete();
    normalVBO.Delete();
    colorVBO.Delete();
    uvVBO.Delete();
    tangentVBO.Delete();
    posVBO.Delete();
    vao.Delete();
    indicesCount = 0;
}

bool MeshRenderer::CheckMeshValidity() const
{
    if (!mesh ||
        mesh->vertices.empty() ||
        mesh->triangles.empty())
    {
        return false;
    }

    return true;
}
