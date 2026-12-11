#include "core/rendering/shader/Shader.h"

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>

#include "core/FallBacks.h"

Shader::Shader(const std::string& vertexCode, const std::string& fragmentCode) {
    InitFromSource(vertexCode, fragmentCode);
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (ID != 0 && glad_glDeleteProgram) {
            glDeleteProgram(ID);
        }
        ID = other.ID;
        other.ID = 0;
    }
    return *this;
}

Shader::~Shader() {
    if (ID != 0 && glad_glDeleteProgram) {
        glDeleteProgram(ID);
    }
}

void Shader::use() const {
    if (ID != 0 && glad_glUseProgram) {
        glUseProgram(ID);
    }
}

void Shader::setBool(const std::string& uniformName, bool value) const {
    GLint location = GetUniformLocation(uniformName);
    if (location != -1) {
        glUniform1i(location, static_cast<int>(value));
    }
}

void Shader::setInt(const std::string& uniformName, int value) const {
    GLint location = GetUniformLocation(uniformName);
    if (location != -1) {
        glUniform1i(location, value);
    }
}

void Shader::setFloat(const std::string& uniformName, float value) const {
    GLint location = GetUniformLocation(uniformName);
    if (location != -1) {
        glUniform1f(location, value);
    }
}

void Shader::setVec2(const std::string& uniformName, const glm::vec2& value) const {
    GLint location = GetUniformLocation(uniformName);
    if (location != -1) {
        glUniform2fv(location, 1, glm::value_ptr(value));
    }
}

void Shader::setVec3(const std::string& uniformName, const glm::vec3& value) const {
    GLint location = GetUniformLocation(uniformName);
    if (location != -1) {
        glUniform3fv(location, 1, glm::value_ptr(value));
    }
}

void Shader::setVec4(const std::string& uniformName, const glm::vec4& value) const {
    GLint location = GetUniformLocation(uniformName);
    if (location != -1) {
        glUniform4fv(location, 1, glm::value_ptr(value));
    }
}

void Shader::setMat4(const std::string& uniformName, const glm::mat4& value) const {
    GLint location = GetUniformLocation(uniformName);
    if (location != -1) {
        glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
    }
}

void Shader::setMat4Array(const std::string& uniformName, const glm::mat4* matrices, int count) const {
    if (!matrices || count <= 0) return;
    GLint location = GetUniformLocation(uniformName);
    if (location != -1) {
        glUniformMatrix4fv(location, count, GL_FALSE, glm::value_ptr(matrices[0]));
    }
}

void Shader::InitFromSource(const std::string& vertexCode, const std::string& fragmentCode) {
    ID = BuildProgram(vertexCode, fragmentCode);
    if (!IsValid()) {
        std::cerr << "ERROR::SHADER::CREATION_FAILED: From source code" << std::endl;
        ID = BuildProgram(FallBacks::VertexShaderCode, FallBacks::FragmentShaderCode);
    }
}

unsigned int Shader::BuildProgram(const std::string& vertexCode, const std::string& fragmentCode) {
    if (vertexCode.empty() || fragmentCode.empty() || !glad_glCreateProgram) return 0;

    GLuint vertex = CompileShader(vertexCode, GL_VERTEX_SHADER);
    if (vertex == 0) {
        return 0;
    }

    GLuint fragment = CompileShader(fragmentCode, GL_FRAGMENT_SHADER);
    if (fragment == 0) {
        glDeleteShader(vertex);
        return 0;
    }

    GLuint programID = glCreateProgram();
    glAttachShader(programID, vertex);
    glAttachShader(programID, fragment);
    glLinkProgram(programID);

    GLint success = 0;
    glGetProgramiv(programID, GL_LINK_STATUS, &success);
    if (!success) {
        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << GetProgramLog(programID) << std::endl;
        glDeleteProgram(programID);
        programID = 0;
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    return programID;
}

int Shader::GetUniformLocation(const std::string& uniformName) const {
    if (ID == 0 || !glad_glGetUniformLocation) {
        return -1;
    }
    return glGetUniformLocation(ID, uniformName.c_str());
}

std::string Shader::GetShaderLog(unsigned int shader) {
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1) {
        return "";
    }

    std::vector<char> log(static_cast<size_t>(length));
    glGetShaderInfoLog(shader, length, nullptr, log.data());
    return std::string(log.data());
}

std::string Shader::GetProgramLog(unsigned int program) {
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1) {
        return "";
    }

    std::vector<char> log(static_cast<size_t>(length));
    glGetProgramInfoLog(program, length, nullptr, log.data());
    return std::string(log.data());
}

unsigned int Shader::CompileShader(const std::string& source, unsigned int shaderType) {
    if (!glad_glCreateShader) return 0;

    const char* shaderCode = source.c_str();
    GLuint shader = glCreateShader(shaderType);
    glShaderSource(shader, 1, &shaderCode, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        const char* shaderTypeName = (shaderType == GL_VERTEX_SHADER) ? "VERTEX" : "FRAGMENT";
        std::cerr << "ERROR::SHADER::" << shaderTypeName << "::COMPILATION_FAILED\n"
                  << GetShaderLog(shader) << std::endl;
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}
