#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

class Shader {
public:
    Shader(const char* vertexPath, const char* fragmentPath);
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;

    void setUniform(GLint location, int value) const;
    void setUniform(GLint location, float value) const;
    void setUniform(GLint location, const glm::vec3& value) const;
    void setUniform(GLint location, const glm::mat4& value) const;

    void setUniform(const char* name, int value) const;
    void setUniform(const char* name, float value) const;
    void setUniform(const char* name, const glm::vec3& value) const;
    void setUniform(const char* name, const glm::mat4& value) const;

    // Keep existing callers working while they migrate to setUniform.
    void setInt(GLint location, int value) const { setUniform(location, value); }
    void setInt(const char* name, int value) const { setUniform(name, value); }
    void setFloat(GLint location, float value) const { setUniform(location, value); }
    void setFloat(const char* name, float value) const { setUniform(name, value); }
    void setVec3(GLint location, const glm::vec3& value) const { setUniform(location, value); }
    void setVec3(const char* name, const glm::vec3& value) const { setUniform(name, value); }
    void setMat4(GLint location, const glm::mat4& value) const { setUniform(location, value); }
    void setMat4(const char* name, const glm::mat4& value) const { setUniform(name, value); }

private:
    static void attachShader(GLuint program, GLenum type, const char* path);

    GLuint program_;
};

inline void Shader::attachShader(GLuint program, GLenum type, const char* path) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error(std::string("Cannot open shader: ") + path);

    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string source = buffer.str();
    const char* code = source.c_str();

    GLuint stage = glCreateShader(type);
    glShaderSource(stage, 1, &code, nullptr);
    glCompileShader(stage);

    GLint compiled;
    glGetShaderiv(stage, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[2048]{};
        glGetShaderInfoLog(stage, sizeof(log), nullptr, log);
        glDeleteShader(stage);
        throw std::runtime_error(std::string(path) + ": " + log);
    }

    glAttachShader(program, stage);
    glDeleteShader(stage); // OpenGL retains the stage while it is attached.
}

inline Shader::Shader(const char* vertexPath, const char* fragmentPath)
    : program_(glCreateProgram()) {
    try {
        attachShader(program_, GL_VERTEX_SHADER, vertexPath);
        attachShader(program_, GL_FRAGMENT_SHADER, fragmentPath);
        glLinkProgram(program_);

        GLint linked;
        glGetProgramiv(program_, GL_LINK_STATUS, &linked);
        if (!linked) {
            char log[2048]{};
            glGetProgramInfoLog(program_, sizeof(log), nullptr, log);
            throw std::runtime_error(std::string("Shader link failed: ") + log);
        }
    } catch (...) {
        glDeleteProgram(program_);
        throw;
    }
}

inline Shader::~Shader() {
    glDeleteProgram(program_);
}

inline void Shader::use() const {
    glUseProgram(program_);
}

inline void Shader::setUniform(GLint location, int value) const {
    glProgramUniform1i(program_, location, value);
}

inline void Shader::setUniform(GLint location, float value) const {
    glProgramUniform1f(program_, location, value);
}

inline void Shader::setUniform(GLint location, const glm::vec3& value) const {
    glProgramUniform3fv(program_, location, 1, glm::value_ptr(value));
}

inline void Shader::setUniform(GLint location, const glm::mat4& value) const {
    glProgramUniformMatrix4fv(program_, location, 1, GL_FALSE, glm::value_ptr(value));
}

inline void Shader::setUniform(const char* name, int value) const {
    setUniform(glGetUniformLocation(program_, name), value);
}

inline void Shader::setUniform(const char* name, float value) const {
    setUniform(glGetUniformLocation(program_, name), value);
}

inline void Shader::setUniform(const char* name, const glm::vec3& value) const {
    setUniform(glGetUniformLocation(program_, name), value);
}

inline void Shader::setUniform(const char* name, const glm::mat4& value) const {
    setUniform(glGetUniformLocation(program_, name), value);
}
