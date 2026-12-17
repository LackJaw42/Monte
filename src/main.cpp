// Compile stb_image's implementation in exactly one translation unit.
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#undef STB_IMAGE_IMPLEMENTATION

#include "Camera.hpp"
#include "ObjectGrid.hpp"
#include "Environment.hpp"
#include "LoadMesh.hpp"
#include "DebugUI.hpp"
#include "Light.hpp"
#include "Material.hpp"
#include "Mesh.hpp"
#include "Profiler.hpp"
#include "Renderer.hpp"
#include "Benchmark.hpp"
#include "Shader.hpp"
#include "Texture.hpp"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <span>
#include <string>
#include <vector>

static void uploadLights(const Shader& shader, std::span<const Light> lights) {
    if (lights.size() > maxLights)
        throw std::runtime_error("Too many lights for basic.frag");

    shader.setUniform(5, static_cast<int>(lights.size()));
    for (std::size_t i = 0; i < lights.size(); ++i) {
        const Light& light = lights[i];
        const int base = 7 + 6 * static_cast<int>(i);
        shader.setUniform(base, static_cast<int>(light.type));
        shader.setUniform(base + 1, light.color * light.intensity);
        if (light.type != LightType::Directional)
            shader.setUniform(base + 2, light.position);
        if (light.type != LightType::Point) {
            if (glm::length(light.direction) == 0.0f)
                throw std::runtime_error("Light direction cannot be zero");
            shader.setUniform(base + 3, glm::normalize(light.direction));
        }
        if (light.type == LightType::Spot) {
            if (light.innerAngle < 0 || light.innerAngle >= light.outerAngle || light.outerAngle > 90)
                throw std::runtime_error("Spotlight requires 0 <= inner angle < outer angle <= 90");
            shader.setUniform(base + 4, std::cos(glm::radians(light.innerAngle)));
            shader.setUniform(base + 5, std::cos(glm::radians(light.outerAngle)));
        }
    }
}

static void render(GLFWwindow* window, bool benchmark) {
    Shader shader(MONTE_ROOT "/shaders/basic.vert", MONTE_ROOT "/shaders/basic.frag");
    Environment environment(MONTE_ROOT "/assets/studio.hdr");
    environment.bind();
    using Space = Texture::ColorSpace;
    Material material{
        .baseColor = Texture(MONTE_ROOT "/assets/DamagedHelmet/Default_albedo.jpg"),
        .metalRoughness = Texture(MONTE_ROOT "/assets/DamagedHelmet/Default_metalRoughness.jpg", Space::Linear),
        .normal = Texture(MONTE_ROOT "/assets/DamagedHelmet/Default_normal.jpg", Space::Linear),
        .occlusion = Texture(MONTE_ROOT "/assets/DamagedHelmet/Default_AO.jpg", Space::Linear),
        .emissive = Texture(MONTE_ROOT "/assets/DamagedHelmet/Default_emissive.jpg"),
    };
    Mesh helmet = loadMesh(MONTE_ROOT "/assets/DamagedHelmet/DamagedHelmet.gltf");
    Renderer renderer(helmet, material);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_FRAMEBUFFER_SRGB);
    glClearColor(0.012f, 0.018f, 0.03f, 1.0f);

    Camera camera({-0.6f, 0.4f, 3.3f}, {-1.75f, 0, 0});

    Profiler profiler;
    std::vector<Light> lights = {
        {.type = LightType::Directional, .intensity = 0.45f, .direction = {-1, -2, -1}},
        {.type = LightType::Point, .color = {1.0f, 0.48f, 0.22f},
         .intensity = 1.4f, .position = {-2, 1, 2}},
        {.type = LightType::Point, .color = {0.2f, 0.5f, 1.0f},
         .intensity = 1.5f, .position = {3, 0, -1}},
        {.type = LightType::Spot, .position = {0, 1, 4}, .direction = {0, -1, -3},
         .innerAngle = 7.0f, .outerAngle = 14.0f},
    };
    uploadLights(shader, lights);

    if (benchmark) {
        runBenchmarks(renderer, shader, environment, helmet, material);
        return;
    }
    auto objects = ObjectGrid{}.create(helmet, material);
    DebugUI ui(window);
    double lastTime = glfwGetTime();
    double lastX = 0, lastY = 0;
    bool looking = false;
    while (!glfwWindowShouldClose(window)) {
        profiler.beginFrame();
        {
            auto timer = profiler.time(Profiler::Input);
            glfwPollEvents();
        }
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            break;

        const double now = glfwGetTime();
        const float deltaTime = static_cast<float>(std::min(now - lastTime, 0.1));
        lastTime = now;

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) {
            glfwWaitEvents();
            continue;
        }

        bool lightsChanged;
        {
            auto timer = profiler.time(Profiler::UI);
            lightsChanged = ui.beginFrame(lights, objects, helmet, material, profiler);
        }

        {
            auto timer = profiler.time(Profiler::Input);
            const bool rightHeld = (looking || !ui.wantsMouse())
                                && glfwGetWindowAttrib(window, GLFW_FOCUSED)
                                && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
            if (rightHeld != looking) {
                looking = rightHeld;
                glfwSetInputMode(window, GLFW_CURSOR, looking ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
                // Reset the reference point so grabbing the cursor never rotates the camera.
                glfwGetCursorPos(window, &lastX, &lastY);
            }
            if (looking) {
                double x, y;
                glfwGetCursorPos(window, &x, &y);
                camera.rotate(static_cast<float>(x - lastX), static_cast<float>(y - lastY));
                lastX = x;
                lastY = y;
            }

            if (!ui.wantsKeyboard()) {
                auto key = [window](int code) {
                    return glfwGetKey(window, code) == GLFW_PRESS ? 1.0f : 0.0f;
                };
                camera.move({key(GLFW_KEY_D) - key(GLFW_KEY_A),
                             key(GLFW_KEY_E) - key(GLFW_KEY_Q),
                             key(GLFW_KEY_W) - key(GLFW_KEY_S)}, deltaTime);
            }
        }

        glm::mat4 viewProjection, skyViewProjection;
        {
            auto timer = profiler.time(Profiler::Setup);
            glViewport(0, 0, width, height);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            if (lightsChanged)
                uploadLights(shader, lights);

            const float aspect = static_cast<float>(width) / height;
            const auto view = camera.view();
            const auto projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
            viewProjection = projection * view;
            // The sky rotates with the view but stays infinitely far away.
            skyViewProjection = projection * glm::mat4(glm::mat3(view));
            shader.setUniform(6, camera.position());
            shader.setUniform(1, view);
            shader.setUniform(2, projection);
            shader.setUniform(104, ui.environmentStrength());
            shader.setUniform(105, ui.exposure());
        }

        renderer.draw(objects, shader, profiler, viewProjection, deltaTime,
                      ui.path(), ui.cullingEnabled(), ui.objectsChanged());
        if (ui.skyboxEnabled()) {
            auto timer = profiler.time(Profiler::Draw);
            environment.drawSkybox(skyViewProjection, ui.skyboxBrightness());
        }

        {
            auto timer = profiler.time(Profiler::UI);
            ui.drawLightMarkers(lights, viewProjection);
            ui.render(renderer.sampleCount(), objects.size(), helmet.triangleCount());
        }
        profiler.finishCpuFrame();
        {
            auto timer = profiler.time(Profiler::Swap);
            glfwSwapBuffers(window);
        }
        profiler.endFrame();
    }
}

static void run(bool benchmark) {
    if (benchmark) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);
    std::unique_ptr<GLFWwindow, decltype(&glfwDestroyWindow)> window(
        glfwCreateWindow(1280, 720, "Monte", nullptr, nullptr), glfwDestroyWindow);
    if (!window)
        throw std::runtime_error("Failed to create OpenGL 4.6 window");

    glfwMakeContextCurrent(window.get());
    if (!gladLoadGL(glfwGetProcAddress))
        throw std::runtime_error("Failed to load OpenGL");
    glfwSwapInterval(benchmark ? 0 : 1);
    render(window.get(), benchmark);
}

int main(int argc, char** argv) {
    const bool benchmark = argc == 2 && std::string(argv[1]) == "--benchmark";
    if (argc > 1 && !benchmark) {
        std::cerr << "Usage: monte [--benchmark]\n";
        return 1;
    }
    glfwSetErrorCallback([](int, const char* message) { std::cerr << message << '\n'; });
    if (!glfwInit())
        return 1;

    try {
        run(benchmark);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        glfwTerminate();
        return 1;
    }
    glfwTerminate();
}
