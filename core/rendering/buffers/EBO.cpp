#include "core/rendering/buffers/EBO.h"

#include <glad/gl.h>
#include <iostream>

EBO::EBO(size_t count, const void* data, unsigned int usage)
    : count(count)
{
    if (count == 0 || !glad_glGenBuffers) {
        this->count = 0;
        return;
    }

    glGenBuffers(1, &ID);
    if (ID == 0) {
        std::cerr << "ERROR::EBO::CREATION_FAILED" << std::endl;
        this->count = 0;
        return;
    }

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(count * sizeof(unsigned int)), data, static_cast<GLenum>(usage));
}

EBO::EBO(const std::vector<unsigned int>& indices, unsigned int usage)
    : EBO(indices.size(), indices.data(), usage)
{
}

void EBO::Bind() const {
    if (ID != 0 && glad_glBindBuffer) {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ID);
    }
}

void EBO::Unbind() {
    if (glad_glBindBuffer) {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    }
}

void EBO::Delete() {
    if (ID != 0 && glad_glDeleteBuffers) {
        glDeleteBuffers(1, &ID);
        ID = 0;
    }
    count = 0;
}
