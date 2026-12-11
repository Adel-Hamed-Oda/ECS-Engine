#pragma once

#include <glm/glm.hpp>
#include <string>

class Shader
{
public:
    struct FromSourceTag {};
    static inline constexpr FromSourceTag FromSource{};

    unsigned int ID = 0;

    Shader() = default;
    Shader(const std::string& vertexCode, const std::string& fragmentCode);

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    Shader(Shader&& other) noexcept : ID(other.ID) {
        other.ID = 0;
    }

    Shader& operator=(Shader&& other) noexcept;

    ~Shader();

    bool IsValid() const { return ID != 0; }
    void use() const;

    void setBool(const std::string& uniformName, bool value) const;
    void setInt(const std::string& uniformName, int value) const;
    void setFloat(const std::string& uniformName, float value) const;
    void setVec2(const std::string& uniformName, const glm::vec2& value) const;
    void setVec3(const std::string& uniformName, const glm::vec3& value) const;
    void setVec4(const std::string& uniformName, const glm::vec4& value) const;
    void setMat4(const std::string& uniformName, const glm::mat4& value) const;
    void setMat4Array(const std::string& uniformName, const glm::mat4* matrices, int count) const;

private:
    void InitFromSource(const std::string& vertexCode, const std::string& fragmentCode);
    static unsigned int BuildProgram(const std::string& vertexCode, const std::string& fragmentCode);
    int GetUniformLocation(const std::string& uniformName) const;
    static std::string GetShaderLog(unsigned int shader);
    static std::string GetProgramLog(unsigned int program);
    static unsigned int CompileShader(const std::string& source, unsigned int shaderType);
};
