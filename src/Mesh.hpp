#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <span>
#include <cstddef>

class Mesh {
public:
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 uv;
    };

    explicit Mesh(std::span<const Vertex> vertices);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    void draw() const;
    void bind() const;
    GLuint getVao() const{return vao_;}
    void drawInstanced(GLsizei instanceCount) const;

private:
    GLuint vao_, vbo_;
    GLsizei vertexCount_;
};

inline Mesh::Mesh(std::span<const Vertex> vertices)
    : vertexCount_(static_cast<GLsizei>(vertices.size())) {
    glCreateVertexArrays(1, &vao_);
    glCreateBuffers(1, &vbo_);
    glNamedBufferStorage(vbo_, vertices.size_bytes(), vertices.data(), 0);
    glVertexArrayVertexBuffer(vao_, 0, vbo_, 0, sizeof(Vertex));

    glVertexArrayAttribFormat(vao_, 0, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, position));
    glVertexArrayAttribFormat(vao_, 1, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, normal));
    glVertexArrayAttribFormat(vao_, 2, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, uv));
    for (GLuint attribute = 0; attribute < 3; ++attribute) {
        glVertexArrayAttribBinding(vao_, attribute, 0);
        glEnableVertexArrayAttrib(vao_, attribute);
    }
}

inline Mesh::~Mesh() {
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
}

inline void Mesh::draw() const {
    glDrawArrays(GL_TRIANGLES, 0, vertexCount_);
}

inline void Mesh::bind() const{
    glBindVertexArray(vao_);
}

inline void Mesh::drawInstanced(GLsizei instanceCount) const {
    glDrawArraysInstanced(GL_TRIANGLES, 0, vertexCount_, instanceCount);
}
