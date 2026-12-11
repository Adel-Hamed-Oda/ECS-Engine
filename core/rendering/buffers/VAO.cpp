#include "core/rendering/buffers/VAO.h"

#include <glad/gl.h>
#include <iostream>

void VAO::Create() {
    if (ID != 0 || !glad_glGenVertexArrays) return;

    glGenVertexArrays(1, &ID);
    if (ID == 0) {
        std::cerr << "ERROR::VAO::CREATION_FAILED" << std::endl;
    }
}

void VAO::Delete() {
    if (ID != 0 && glad_glDeleteVertexArrays) {
        glDeleteVertexArrays(1, &ID);
        ID = 0;
    }
}

void VAO::Bind() const {
    if (ID != 0 && glad_glBindVertexArray) {
        glBindVertexArray(ID);
    }
}

void VAO::Unbind() {
    if (glad_glBindVertexArray) {
        glBindVertexArray(0);
    }
}

void VAO::LinkAttrib(
    const VBO& vbo,
    unsigned int layout,
    int numComponents,
    unsigned int type,
    int stride,
    const void* offset,
    unsigned char normalized
) const {
    if (ID == 0 || !vbo.IsValid() || !glad_glVertexAttribPointer) return;

    Bind();
    vbo.Bind();
    glVertexAttribPointer(
        static_cast<GLuint>(layout),
        static_cast<GLint>(numComponents),
        static_cast<GLenum>(type),
        static_cast<GLboolean>(normalized),
        static_cast<GLsizei>(stride),
        offset
    );
    glEnableVertexAttribArray(static_cast<GLuint>(layout));
    VBO::Unbind();
}

void VAO::LinkAttribI(
    const VBO& vbo,
    unsigned int layout,
    int numComponents,
    unsigned int type,
    int stride,
    const void* offset
) const {
    if (ID == 0 || !vbo.IsValid() || !glad_glVertexAttribIPointer) return;

    Bind();
    vbo.Bind();
    glVertexAttribIPointer(
        static_cast<GLuint>(layout),
        static_cast<GLint>(numComponents),
        static_cast<GLenum>(type),
        static_cast<GLsizei>(stride),
        offset
    );
    glEnableVertexAttribArray(static_cast<GLuint>(layout));
    VBO::Unbind();
}

void VAO::LinkEBO(const EBO& ebo) const {
    if (ID == 0 || !ebo.IsValid()) return;

    Bind();
    ebo.Bind();
}
