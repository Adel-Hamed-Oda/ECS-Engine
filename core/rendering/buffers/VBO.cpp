#include "core/rendering/buffers/VBO.h"

#include <glad/gl.h>
#include <iostream>

VBO::VBO(std::ptrdiff_t sizeInBytes, const void* data, unsigned int usage) {
    if (sizeInBytes <= 0 || !glad_glGenBuffers) return;

    glGenBuffers(1, &ID);
    if (ID == 0) {
        std::cerr << "ERROR::VBO::CREATION_FAILED" << std::endl;
        return;
    }

    glBindBuffer(GL_ARRAY_BUFFER, ID);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeInBytes), data, static_cast<GLenum>(usage));
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void VBO::Bind() const {
    if (ID != 0 && glad_glBindBuffer) {
        glBindBuffer(GL_ARRAY_BUFFER, ID);
    }
}

void VBO::Unbind() {
    if (glad_glBindBuffer) {
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
}

void VBO::Delete() {
    if (ID != 0 && glad_glDeleteBuffers) {
        glDeleteBuffers(1, &ID);
        ID = 0;
    }
}
