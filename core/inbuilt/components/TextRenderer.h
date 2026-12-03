#pragma once

#include <string>
#include <memory>
#include <utility>
#include <glm/glm.hpp>

#include "core/rendering/buffers/VAO.h"
#include "core/rendering/buffers/VBO.h"
#include "core/rendering/font/Font.h"
#include "core/rendering/shader/Shader.h"
#include "core/inbuilt/components/Transform2D.h"
#include "core/rendering/material/ScreenspaceMaterial.h"
#include "core/rendering/material/TextMaterial.h"

struct TextRenderer {
    friend class Renderer;

public:
    std::string text = "";
    std::shared_ptr<Font> font;
    std::shared_ptr<ScreenspaceMaterial> material;

    TextRenderer(
        std::string text = "",
        std::shared_ptr<Font> font = nullptr,
        std::shared_ptr<ScreenspaceMaterial> material = nullptr
    )
        : text(std::move(text)), font(std::move(font)), material(std::move(material))
    {
        InitializeBuffers();
    }

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    TextRenderer(TextRenderer&& other) noexcept
        : text(std::move(other.text)),
          font(std::move(other.font)),
          material(std::move(other.material)),
          vao(std::move(other.vao)),
          positionVBO(std::move(other.positionVBO)),
          normalVBO(std::move(other.normalVBO)),
          colorVBO(std::move(other.colorVBO)),
          uvVBO(std::move(other.uvVBO))
    {
    }

    TextRenderer& operator=(TextRenderer&& other) noexcept
    {
        if (this != &other)
        {
            Cleanup();

            text = std::move(other.text);
            font = std::move(other.font);
            material = std::move(other.material);
            vao = std::move(other.vao);
            positionVBO = std::move(other.positionVBO);
            normalVBO = std::move(other.normalVBO);
            colorVBO = std::move(other.colorVBO);
            uvVBO = std::move(other.uvVBO);
        }
        return *this;
    }

    ~TextRenderer() { Cleanup(); }

    void Draw(
        const Transform2D* transform2D,
        const glm::mat4& viewProj,
        const glm::vec3& color = glm::vec3(1.0f)
    ) const;

private:
    mutable VAO vao;
    mutable VBO positionVBO;
    VBO normalVBO;
    VBO colorVBO;
    VBO uvVBO;

    void Cleanup();
    void InitializeBuffers() const;
};
