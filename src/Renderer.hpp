#pragma once

#include "GpuBatch.hpp"
#include "InstanceData.hpp"
#include "Profiler.hpp"
#include "RenderBatch.hpp"
#include "RenderPath.hpp"
#include <algorithm>
#include <span>
#include <vector>

inline void drawIndividual(const Shader& shader, std::span<const SceneObject* const> objects) {
    const Mesh* currentMesh = nullptr;
    const Material* currentMaterial = nullptr;
    for (const auto* object : objects) {
        if (object->getMaterial() != currentMaterial) {
            currentMaterial = object->getMaterial();
            currentMaterial->bind(shader);
        }
        if (object->getMesh() != currentMesh) {
            currentMesh = object->getMesh();
            currentMesh->bind();
        }
        object->draw(shader);
    }
}

inline void collectBatches(std::span<const SceneObject* const> objects,
                           std::vector<RenderBatch>& batches) {
    for (auto& batch : batches)
        batch.clear();

    for (const auto* object : objects) {
        const auto& mesh = *object->getMesh();
        const auto& material = *object->getMaterial();
        auto it = std::find_if(batches.begin(), batches.end(), [&](const RenderBatch& batch) {
            return batch.matches(mesh, material);
        });
        auto& batch = it == batches.end() ? batches.emplace_back(mesh, material) : *it;
        batch.addModelMatrix(object->transform.modelMatrix());
    }
}

// The object paths support heterogeneous batches. Packed paths target the shared helmet grid.
class Renderer {
public:
    Renderer(const Mesh& mesh, const Material& material)
        : mesh_(mesh), material_(material), packedBatch_(mesh, material) {}

    void draw(std::span<SceneObject> objects, const Shader& shader, Profiler& profiler,
              const glm::mat4& vp, float dt, RenderPath path, bool culling, bool edited) {
        const bool rebuild = edited || path != path_ || objects.size() != count_;
        path_ = path;
        count_ = objects.size();
        submitted_ = 0;
        if (rebuild) gpu_.resetSample();
        if (objects.empty()) return;

        const bool packed = usesGPU(path) || path == RenderPath::Packed;
        const bool multi = path == RenderPath::MultiDraw;
        bool changed = rebuild;
        {
            auto timer = profiler.time(Profiler::Transforms);
            if (packed) {
                if (rebuild) data_.rebuild(objects);
                changed |= data_.animate(objects, dt);
            } else {
                for (auto& object : objects) {
                    if (object.autoRotate) object.transform.rotate({0, 0.5f, 0}, dt);
                    object.transform.modelMatrix();
                }
            }
        }
        if (usesGPU(path)) {
            {
                auto timer = profiler.time(Profiler::Upload);
                gpu_.prepare(mesh_, data_.models, changed, multi);
            }
            {
                auto timer = profiler.time(Profiler::Visibility);
                gpu_.dispatch(vp, mesh_.bounds(), culling, multi);
            }
        } else {
            cpuVisibility(objects, vp, culling, profiler);
        }

        auto timer = profiler.time(Profiler::Draw);
        shader.use();
        shader.setUniform(103, path != RenderPath::Individual);
        if (usesGPU(path)) {
            material_.bind(shader);
            gpu_.draw(mesh_, multi);
        } else if (path == RenderPath::Packed) {
            packedBatch_.draw(shader);
        } else if (path == RenderPath::Instanced) {
            for (const auto& batch : batches_) batch.draw(shader);
        } else {
            drawIndividual(shader, visible_);
        }
    }

    std::optional<std::size_t> sampleCount() {
        if (!usesGPU(path_) || !count_) return submitted_;
        return gpu_.sampleCount();
    }

    std::size_t submitted() const {
        return usesGPU(path_) && count_ ? gpu_.submitted() : submitted_;
    }

private:
    const Mesh& mesh_;
    const Material& material_;
    RenderPath path_ = RenderPath::Individual;
    std::size_t count_ = 0, submitted_ = 0;
    std::vector<const SceneObject*> visible_;
    std::vector<RenderBatch> batches_;
    InstanceData data_;
    RenderBatch packedBatch_;
    GpuBatch gpu_;

    void cpuVisibility(std::span<const SceneObject> objects, const glm::mat4& vp,
                       bool culling, Profiler& profiler) {
        {
            auto timer = profiler.time(Profiler::Visibility);
            const Frustum frustum(vp);
            if (path_ == RenderPath::Packed) {
                // Fuse selection and compaction into one sequential pass.
                packedBatch_.clear();
                for (const auto& model : data_.models) {
                    if (!culling || frustum.intersects(mesh_.bounds(), model)) {
                        packedBatch_.addModelMatrix(model);
                        ++submitted_;
                    }
                }
            } else {
                visible_.clear();
                for (const auto& object : objects)
                    if (!culling || frustum.intersects(object.getMesh()->bounds(), object.transform.modelMatrix()))
                        visible_.push_back(&object);
                submitted_ = visible_.size();
            }
        }
        if (path_ == RenderPath::Instanced) {
            auto timer = profiler.time(Profiler::Batching);
            collectBatches(visible_, batches_);
        }
        if (path_ == RenderPath::Individual) return;
        auto timer = profiler.time(Profiler::Upload);
        if (path_ == RenderPath::Packed)
            packedBatch_.upload();
        else
            for (auto& batch : batches_) batch.upload();
    }
};
