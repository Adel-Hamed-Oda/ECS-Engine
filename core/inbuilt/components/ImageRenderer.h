#pragma once

#include <memory>
#include <utility>
#include <glm/glm.hpp>

#include "core/rendering/buffers/VAO.h"
#include "core/rendering/buffers/VBO.h"
#include "core/rendering/texture/Texture.h"
#include "core/rendering/shader/Shader.h"
#include "core/inbuilt/components/Transform2D.h"
#include "core/rendering/material/ImageMaterial.h"

struct ImageRenderer {
    friend class Renderer;

public:
    std::shared_ptr<Texture> texture = nullptr;
    std::shared_ptr<ImageMaterial> material = nullptr;
    glm::vec4 color = glm::vec4(1.0f);

    ImageRenderer(
        std::shared_ptr<Texture> texture = nullptr,
        std::shared_ptr<ImageMaterial> material = nullptr,
        const glm::vec4& color = glm::vec4(1.0f)
    )
        : texture(std::move(texture)),
          material(std::move(material)),
          color(color)
    {
        if (!this->material)
        {
            this->material = std::make_shared<ImageMaterial>(nullptr, this->texture, this->color);
        }
        InitializeBuffers();
    }

    ImageRenderer(const ImageRenderer&) = delete;
    ImageRenderer& operator=(const ImageRenderer&) = delete;

    ImageRenderer(ImageRenderer&& other) noexcept
        : texture(std::move(other.texture)),
          material(std::move(other.material)),
          color(other.color),
          vao(std::move(other.vao)),
          vbo(std::move(other.vbo))
    {
    }

    ImageRenderer& operator=(ImageRenderer&& other) noexcept
    {
        if (this != &other)
        {
            Cleanup();

            texture = std::move(other.texture);
            material = std::move(other.material);
            color = other.color;
            vao = std::move(other.vao);
            vbo = std::move(other.vbo);
        }
        return *this;
    }

    ~ImageRenderer() { Cleanup(); }

    void Draw(
        const Transform2D* transform2D,
        const glm::mat4& viewProj,
        const glm::vec4& tint = glm::vec4(1.0f)
    ) const;

private:
    mutable VAO vao;
    mutable VBO vbo;

    void Cleanup();
    void InitializeBuffers() const;
};
