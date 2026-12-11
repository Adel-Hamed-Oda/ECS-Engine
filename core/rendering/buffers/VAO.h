#pragma once

#include "core/rendering/buffers/VBO.h"
#include "core/rendering/buffers/EBO.h"

class VAO {
public:
    unsigned int ID = 0;

    VAO() {
        Create();
    }

    VAO(const VAO&) = delete;
    VAO& operator=(const VAO&) = delete;

    VAO(VAO&& other) noexcept : ID(other.ID) {
        other.ID = 0;
    }

    VAO& operator=(VAO&& other) noexcept {
        if (this != &other) {
            Delete();
            ID = other.ID;
            other.ID = 0;
        }
        return *this;
    }

    ~VAO() {
        Delete();
    }

    void Create();
    void Delete();

    bool IsValid() const { return ID != 0; }
    void Bind() const;
    static void Unbind();

    void LinkAttrib(
        const VBO& vbo,
        unsigned int layout,
        int numComponents,
        unsigned int type,
        int stride,
        const void* offset = nullptr,
        unsigned char normalized = 0
    ) const;

    void LinkAttribI(
        const VBO& vbo,
        unsigned int layout,
        int numComponents,
        unsigned int type,
        int stride,
        const void* offset = nullptr
    ) const;

    void LinkEBO(const EBO& ebo) const;
};
