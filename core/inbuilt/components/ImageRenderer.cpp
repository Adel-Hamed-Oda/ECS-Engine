#include "core/inbuilt/components/ImageRenderer.h"

#include <glad/gl.h>

void ImageRenderer::Draw(
    const Transform2D* transform2D,
    const glm::mat4& viewProj,
    const glm::vec4& tint
) const
{
    if (!vbo.IsValid())
    {
        InitializeBuffers();
    }
    if (!vao.IsValid() || !vbo.IsValid())
        return;

    if (transform2D && (transform2D->scale.x <= 0.0f || transform2D->scale.y <= 0.0f))
        return;

    ImageMaterial* mat = material.get();
    if (mat)
    {
        mat->texture = (texture && texture->IsValid()) ? texture : nullptr;
        mat->color = color * tint;
        mat->ApplyMaterial(transform2D, viewProj);
    }

    vao.Bind();
    glDrawArrays(GL_TRIANGLES, 0, 6);
    VAO::Unbind();

    if (texture && texture->IsValid())
    {
        Texture::Unbind(0);
    }
}

void ImageRenderer::Cleanup()
{
    vbo.Delete();
    vao.Delete();
}

void ImageRenderer::InitializeBuffers() const
{
    if (!vao.IsValid()) vao.Create();
    if (!vao.IsValid()) return;

    // Standard unit quad: (0,0) to (1,1) with matching UVs
    const float quadVertices[6 * 4] = {
        // Pos (x, y)    UV (u, v)
        0.0f, 0.0f,      0.0f, 0.0f,
        1.0f, 0.0f,      1.0f, 0.0f,
        1.0f, 1.0f,      1.0f, 1.0f,

        0.0f, 0.0f,      0.0f, 0.0f,
        1.0f, 1.0f,      1.0f, 1.0f,
        0.0f, 1.0f,      0.0f, 1.0f
    };

    vbo = VBO(sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    vao.LinkAttrib(vbo, 0, 4, GL_FLOAT, 4 * sizeof(float), nullptr);

    VAO::Unbind();
    VBO::Unbind();
}
