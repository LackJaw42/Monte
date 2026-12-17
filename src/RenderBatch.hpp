#pragma once

#include "Material.hpp"
#include "Mesh.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

class RenderBatch {
public:
    // The mesh and material must outlive the batch.
    RenderBatch(const Mesh& mesh, const Material& material)
        : mesh_(mesh), material_(material) {
        const GLuint vao = mesh_.getVao();
        // A mat4 occupies four consecutive attributes on instance binding 1.
        for (GLuint column = 0; column < 4; ++column) {
            const GLuint attribute = 3 + column;
            glEnableVertexArrayAttrib(vao, attribute);
            glVertexArrayAttribFormat(vao, attribute, 4, GL_FLOAT, GL_FALSE,
                                      column * sizeof(glm::vec4));
            glVertexArrayAttribBinding(vao, attribute, 1);
        }
        glVertexArrayBindingDivisor(vao, 1, 1);
    }

    ~RenderBatch() {
        glDeleteBuffers(1, &instanceVbo_);
    }

    RenderBatch(const RenderBatch&) = delete;
    RenderBatch& operator=(const RenderBatch&) = delete;

    RenderBatch(RenderBatch&& other) noexcept
        : mesh_(other.mesh_), material_(other.material_),
          instanceVbo_(std::exchange(other.instanceVbo_, 0)),
          instanceMatrices_(std::move(other.instanceMatrices_)),
          capacity_(std::exchange(other.capacity_, 0)) {}

    RenderBatch& operator=(RenderBatch&&) = delete;

    bool matches(const Mesh& mesh, const Material& material) const {
        return &mesh_ == &mesh && &material_ == &material;
    }

    void clear() { instanceMatrices_.clear(); }

    void addModelMatrix(const glm::mat4& modelMatrix) {
        instanceMatrices_.push_back(modelMatrix);
    }

    void draw(const Shader& shader) {
        if (instanceMatrices_.empty())
            return;

        ensureCapacity();
        glNamedBufferSubData(instanceVbo_, 0, instanceMatrices_.size() * sizeof(glm::mat4),
                             instanceMatrices_.data());

        // Batches with different materials can share the same mesh VAO.
        glVertexArrayVertexBuffer(mesh_.getVao(), 1, instanceVbo_, 0, sizeof(glm::mat4));
        material_.bind(shader);
        mesh_.bind();
        mesh_.drawInstanced(static_cast<GLsizei>(instanceMatrices_.size()));
    }

private:
    const Mesh& mesh_;
    const Material& material_;
    GLuint instanceVbo_ = 0;
    std::vector<glm::mat4> instanceMatrices_;
    std::size_t capacity_ = 0;

    void ensureCapacity() {
        if (instanceMatrices_.size() <= capacity_)
            return;

        capacity_ = std::max(instanceMatrices_.size(), capacity_ * 2);
        GLuint newBuffer;
        glCreateBuffers(1, &newBuffer);
        glNamedBufferStorage(newBuffer, capacity_ * sizeof(glm::mat4),
                             nullptr, GL_DYNAMIC_STORAGE_BIT);
        glDeleteBuffers(1, &instanceVbo_);
        instanceVbo_ = newBuffer;
    }
};
