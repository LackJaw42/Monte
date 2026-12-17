#pragma once

#include "Mesh.hpp"
#include "Shader.hpp"
#include <span>
#include <optional>
#include <vector>

class GpuBatch {
    struct Command {
        GLuint count, instanceCount, firstIndex;
        GLint baseVertex;
        GLuint baseInstance;
    };
    static_assert(sizeof(Command) == 20 && sizeof(glm::mat4) == 64);
    static constexpr GLuint groupSize = 256; // cull.comp local_size_x

    Shader compute_{MONTE_ROOT "/shaders/cull.comp"};
    GLuint models_, visible_, commands_;
    std::vector<Command> initial_;
    GLuint count_ = 0;
    GLuint snapshot_;
    GLsync pending_ = nullptr;
    std::vector<Command> sample_;
    std::optional<std::size_t> lastCount_;

    static std::size_t readCount(GLuint buffer, std::vector<Command>& commands) {
        glGetNamedBufferSubData(buffer, 0, commands.size() * sizeof(Command), commands.data());
        std::size_t total = 0;
        for (const auto& command : commands)
            total += command.instanceCount;
        return total;
    }

public:
    GpuBatch() {
        glCreateBuffers(1, &snapshot_);
        glCreateBuffers(1, &models_);
        glCreateBuffers(1, &visible_);
        glCreateBuffers(1, &commands_);
    }
    GpuBatch(const GpuBatch&) = delete;
    GpuBatch& operator=(const GpuBatch&) = delete;
    ~GpuBatch() {
        if (pending_) glDeleteSync(pending_);
        glDeleteBuffers(1, &snapshot_);
        glDeleteBuffers(1, &commands_);
        glDeleteBuffers(1, &visible_);
        glDeleteBuffers(1, &models_);
    }

    void prepare(const Mesh& mesh, std::span<const glm::mat4> matrices, bool changed, bool multi) {
        const auto count = static_cast<GLuint>(matrices.size());
        if (count != count_) {
            count_ = count;
            glNamedBufferData(models_, matrices.size_bytes(), matrices.data(), GL_DYNAMIC_DRAW);
            glNamedBufferData(visible_, matrices.size_bytes(), nullptr, GL_DYNAMIC_COPY);
        } else if (changed) {
            glNamedBufferSubData(models_, 0, matrices.size_bytes(), matrices.data());
        }

        const GLuint draws = multi ? (count + groupSize - 1) / groupSize : 1;
        if (draws != initial_.size()) {
            initial_.resize(draws);
            for (GLuint i = 0; i < draws; ++i)
                initial_[i] = {static_cast<GLuint>(mesh.indexCount()), 0, 0, 0, i * groupSize};
        }
        // Reset only the command list. Compute fills instanceCount without CPU readback.
        glNamedBufferData(commands_, draws * sizeof(Command), initial_.data(), GL_STREAM_DRAW);
    }

    void dispatch(const glm::mat4& vp, const BoundingBox& bounds, bool culling, bool multi) {
        compute_.use();
        compute_.setUniform(0, vp);
        compute_.setUniform(1, bounds.center);
        compute_.setUniform(2, bounds.halfExtent);
        compute_.setUniform(3, static_cast<int>(count_));
        compute_.setUniform(4, culling);
        compute_.setUniform(5, multi);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, models_);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, visible_);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, commands_);
        // Reuse the output only after prior vertex fetches have consumed it.
        glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
        glDispatchCompute((count_ + groupSize - 1) / groupSize, 1, 1);
        glMemoryBarrier(GL_COMMAND_BARRIER_BIT | GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT |
                        GL_BUFFER_UPDATE_BARRIER_BIT);
    }

    void draw(const Mesh& mesh, bool multi) const {
        mesh.bindInstances(visible_);
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, commands_);
        if (multi)
            glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, nullptr, initial_.size(), 0);
        else
            glDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, nullptr);
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
    }

    void resetSample() {
        if (pending_) glDeleteSync(pending_);
        pending_ = nullptr;
        lastCount_.reset();
    }

    // Poll a separate copy so the UI never waits for this frame's draws.
    std::optional<std::size_t> sampleCount() {
        if (pending_) {
            const auto status = glClientWaitSync(pending_, GL_SYNC_FLUSH_COMMANDS_BIT, 0);
            if (status == GL_TIMEOUT_EXPIRED) return lastCount_;
            if (status == GL_WAIT_FAILED) throw std::runtime_error("GPU count query failed");
            glDeleteSync(pending_);
            pending_ = nullptr;
            lastCount_ = readCount(snapshot_, sample_);
        }
        sample_.resize(initial_.size());
        const auto bytes = sample_.size() * sizeof(Command);
        glNamedBufferData(snapshot_, bytes, nullptr, GL_STREAM_READ);
        glCopyNamedBufferSubData(commands_, snapshot_, 0, 0, bytes);
        pending_ = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
        return lastCount_;
    }

    // Synchronous validation only, outside benchmark timing.
    std::size_t submitted() const {
        auto commands = initial_;
        return readCount(commands_, commands);
    }
};
