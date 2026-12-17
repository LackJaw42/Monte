#pragma once

#include "Frustum.hpp"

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
        glm::vec4 tangent; // xyz direction, w bitangent sign
    };

    explicit Mesh(std::span<const Vertex> vertices, std::span<const GLuint> indices);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    const BoundingBox& bounds() const { return bounds_; }
    GLsizei triangleCount() const { return indexCount_ / 3; }
    void draw() const;
    void bind() const {
        for (GLuint i = 3; i <= 6; ++i) glDisableVertexArrayAttrib(vao_, i);
        glBindVertexArray(vao_);
    }
    GLsizei indexCount() const { return indexCount_; }
    void bindInstances(GLuint buffer) const {
        glVertexArrayVertexBuffer(vao_, 1, buffer, 0, sizeof(glm::mat4));
        for (GLuint i = 3; i <= 6; ++i) glEnableVertexArrayAttrib(vao_, i);
        glBindVertexArray(vao_);
    }
    void drawInstanced(GLsizei instanceCount) const;

private:
    GLuint vao_, vbo_, ebo_;
    GLsizei indexCount_;
    BoundingBox bounds_;
};

inline Mesh::Mesh(std::span<const Vertex> vertices, std::span<const GLuint> indices)
    : indexCount_(static_cast<GLsizei>(indices.size())) {
    if (!vertices.empty()) {
        auto low = vertices.front().position;
        auto high = low;
        for (const auto& vertex : vertices) {
            low = glm::min(low, vertex.position);
            high = glm::max(high, vertex.position);
        }
        bounds_ = {(low + high) * 0.5f, (high - low) * 0.5f};
    }

    glCreateVertexArrays(1, &vao_);
    glCreateBuffers(1, &vbo_);
    glNamedBufferStorage(vbo_, vertices.size_bytes(), vertices.data(), 0);
    glVertexArrayVertexBuffer(vao_, 0, vbo_, 0, sizeof(Vertex));

    glCreateBuffers(1, &ebo_);
    glNamedBufferStorage(ebo_, indices.size_bytes(), indices.data(), 0);
    glVertexArrayElementBuffer(vao_, ebo_);

    glVertexArrayAttribFormat(vao_, 0, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, position));
    glVertexArrayAttribFormat(vao_, 1, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, normal));
    glVertexArrayAttribFormat(vao_, 2, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, uv));
    // Locations 3 through 6 hold the instance matrix.
    glVertexArrayAttribFormat(vao_, 7, 4, GL_FLOAT, GL_FALSE, offsetof(Vertex, tangent));
    for (GLuint attribute : {0u, 1u, 2u, 7u}) {
        glVertexArrayAttribBinding(vao_, attribute, 0);
        glEnableVertexArrayAttrib(vao_, attribute);
    }
    for (GLuint column = 0; column < 4; ++column) {
        const GLuint attribute = 3 + column;
        glVertexArrayAttribFormat(vao_, attribute, 4, GL_FLOAT, GL_FALSE, column * sizeof(glm::vec4));
        glVertexArrayAttribBinding(vao_, attribute, 1);
    }
    glVertexArrayBindingDivisor(vao_, 1, 1);
}

inline Mesh::~Mesh() {
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
    glDeleteBuffers(1, &ebo_);
}

inline void Mesh::draw() const {
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
}

inline void Mesh::drawInstanced(GLsizei instanceCount) const {
    glDrawElementsInstanced(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr, instanceCount);
}
