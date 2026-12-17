#pragma once

#include "Camera.hpp"
#include "Environment.hpp"
#include "ObjectGrid.hpp"
#include "Renderer.hpp"
#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>

namespace benchmark {
struct Case {
    const char* name;
    ObjectGrid grid;
    Camera camera;
    bool rotate = false;
    bool cull = true;
};

struct Samples {
    static constexpr int size = 30;
    std::array<double, size> values{};

    double median() {
        std::sort(values.begin(), values.end());
        return (values[size / 2 - 1] + values[size / 2]) / 2;
    }
};

struct Timer {
    GLuint id;
    Timer() { glGenQueries(1, &id); }
    ~Timer() { glDeleteQueries(1, &id); }
    Timer(const Timer&) = delete;
    Timer& operator=(const Timer&) = delete;
};

inline void comparePaths(const Case& test, Renderer& renderer, const Shader& shader,
                         const Environment& environment, const Mesh& mesh, const Material& material) {
    constexpr int width = 1280, height = 720, warmup = 10;
    glViewport(0, 0, width, height);
    const auto view = test.camera.view();
    const auto projection = glm::perspective(glm::radians(45.0f), float(width) / height, 0.1f, 100.0f);
    const auto vp = projection * view;
    const auto sky = projection * glm::mat4(glm::mat3(view));
    shader.setUniform(1, view);
    shader.setUniform(2, projection);
    shader.setUniform(6, test.camera.position());
    shader.setUniform(104, 1.0f);
    shader.setUniform(105, 1.0f);

    Timer timer;
    std::vector<unsigned char> reference;
    std::size_t expected = 0;
    for (RenderPath path : {RenderPath::Individual, RenderPath::Instanced, RenderPath::Packed,
                            RenderPath::Indirect, RenderPath::MultiDraw}) {
        auto objects = test.grid.create(mesh, material);
        if (test.rotate)
            for (auto& object : objects) object.autoRotate = true;
        Profiler profiler;
        Samples cpu, gpu, wall, transforms, visibility;
        glFinish();
        for (int frame = -warmup; frame < Samples::size; ++frame) {
            const auto start = ScopedTimer::Clock::now();
            profiler.beginFrame();
            glBeginQuery(GL_TIME_ELAPSED, timer.id);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            renderer.draw(objects, shader, profiler, vp, 1.0f / 60, path, test.cull, frame == -warmup);
            environment.drawSkybox(sky, 1.0f);
            glEndQuery(GL_TIME_ELAPSED);
            profiler.finishCpuFrame();
            // Serialize benchmark frames only. Exclude the wait from CPU submission time.
            glFinish();
            const auto end = ScopedTimer::Clock::now();
            profiler.endFrame();
            if (frame < 0) continue;
            GLuint64 ns;
            glGetQueryObjectui64v(timer.id, GL_QUERY_RESULT, &ns);
            gpu.values[frame] = ns / 1e6;
            wall.values[frame] = std::chrono::duration<double, std::milli>(end - start).count();
            cpu.values[frame] = profiler.last(Profiler::CpuFrame);
            transforms.values[frame] = profiler.last(Profiler::Transforms);
            visibility.values[frame] = profiler.last(Profiler::Visibility);
        }

        const auto count = renderer.submitted();
        std::vector<unsigned char> pixels(width * height * 3);
        glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("OpenGL benchmark error");
        if (path == RenderPath::Individual) {
            reference = pixels;
            expected = count;
        }
        if (count != expected || (!test.cull && count != objects.size()))
            throw std::runtime_error("Submitted count differs from reference");
        // Parallel compaction can resolve equal-depth fragments in a different order.
        std::size_t differences = 0;
        for (std::size_t i = 0; i < pixels.size(); ++i)
            differences += pixels[i] != reference[i];
        if (differences > pixels.size() / 1000)
            throw std::runtime_error("Frame differs from reference by more than 0.1% of channels");

        std::cout << test.name << ',' << objects.size() << ',' << count << ','
                  << pathNames[static_cast<int>(path)] << ',' << transforms.median() << ','
                  << visibility.median() << ',' << cpu.median() << ',' << gpu.median() << ','
                  << wall.median() << ',' << differences << std::endl;
    }
}
} // namespace benchmark

inline void runBenchmarks(Renderer& renderer, const Shader& shader, const Environment& environment,
                          const Mesh& mesh, const Material& material) {
    std::cerr << glGetString(GL_RENDERER) << " / " << glGetString(GL_VERSION) << '\n';
    std::cout << std::fixed << std::setprecision(5)
              << "case,objects,submitted,path,transform_ms,visibility_ms,cpu_ms,gpu_ms,wall_ms,changed_channels\n";
    const Camera close({-0.6f, 0.4f, 3.3f}, {-1.75f, 0, 0});
    const Camera wide({0, 33, 55}, {0, 33, 0});
    const Camera away({0, 0, 4}, {0, 0, 5});
    const benchmark::Case cases[] = {
        {"small", {{10, 2, 10}}, close},
        {"close", {}, close},
        {"wide", {}, wide},
        {"unculled", {}, close, false, false},
        {"animated", {}, close, true},
        {"away", {{100, 100, 10}}, away},
    };
    for (const auto& test : cases)
        benchmark::comparePaths(test, renderer, shader, environment, mesh, material);
}
