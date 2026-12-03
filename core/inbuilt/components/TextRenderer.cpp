#include "core/inbuilt/components/TextRenderer.h"

#include <glad/gl.h>

void TextRenderer::Draw(
    const Transform2D* transform2D,
    const glm::mat4& viewProj,
    const glm::vec3& color
) const
{
    if (!positionVBO.IsValid())
    {
        InitializeBuffers();
    }
    if (!vao.IsValid() || !positionVBO.IsValid() || !font || !font->IsValid() || text.empty())
        return;

    if (material)
    {
        material->ApplyMaterial(transform2D, viewProj);
        if (material->shader && material->shader->IsValid() && color != glm::vec3(1.0f))
        {
            material->shader->setVec3("textColor", color);
        }
    }

    float x = transform2D ? transform2D->position.x : 0.0f;
    float y = transform2D ? transform2D->position.y : 0.0f;
    glm::vec2 scale = transform2D ? transform2D->scale : glm::vec2(1.0f);

    glActiveTexture(GL_TEXTURE0);
    vao.Bind();
    positionVBO.Bind();

    // iterate through all characters
    for (const char c : text)
    {
        const Font::Character* ch = font->GetCharacter(c);
        if (!ch)
            continue;

        const float w = static_cast<float>(ch->Size.x) * scale.x;
        const float h = static_cast<float>(ch->Size.y) * scale.y;

        if (ch->TextureID != 0 && w > 0.0f && h > 0.0f)
        {
            const float xpos = x + static_cast<float>(ch->Bearing.x) * scale.x;
            const float ypos = y - static_cast<float>(ch->Size.y - ch->Bearing.y) * scale.y;

            // update VBO for each character
            const float vertices[6][4] = {
                { xpos,     ypos + h,   0.0f, 0.0f },
                { xpos,     ypos,       0.0f, 1.0f },
                { xpos + w, ypos,       1.0f, 1.0f },

                { xpos,     ypos + h,   0.0f, 0.0f },
                { xpos + w, ypos,       1.0f, 1.0f },
                { xpos + w, ypos + h,   1.0f, 0.0f }
            };

            // render glyph texture over quad
            glBindTexture(GL_TEXTURE_2D, ch->TextureID);
            // update content of VBO memory
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
            // render quad
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }

        // now advance cursors for next glyph (note that advance is number of 1/64 pixels)
        x += static_cast<float>(ch->Advance >> 6) * scale.x; // bitshift by 6 to get value in pixels (2^6 = 64)
    }

    VBO::Unbind();
    VAO::Unbind();
    glBindTexture(GL_TEXTURE_2D, 0);
}

void TextRenderer::Cleanup()
{
    positionVBO.Delete();
    normalVBO.Delete();
    colorVBO.Delete();
    uvVBO.Delete();
    vao.Delete();
}

void TextRenderer::InitializeBuffers() const
{
    if (!vao.IsValid()) vao.Create();
    if (!vao.IsValid()) return;

    positionVBO = VBO(sizeof(float) * 6 * 4, nullptr, GL_DYNAMIC_DRAW);
    vao.LinkAttrib(positionVBO, 0, 4, GL_FLOAT, 4 * sizeof(float), nullptr);

    VAO::Unbind();
    VBO::Unbind();
}
