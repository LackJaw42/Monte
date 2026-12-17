// Compile stb_image's implementation in exactly one translation unit.
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#undef STB_IMAGE_IMPLEMENTATION

#include "Camera.hpp"
#include "CubeGrid.hpp"
#include "DebugUI.hpp"
#include "Light.hpp"
#include "Material.hpp"
#include "Mesh.hpp"
#include "RenderBatch.hpp"
#include "SceneObject.hpp"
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

static std::vector<Mesh::Vertex> cubeVertices() {
    std::vector<Mesh::Vertex> vertices;
    // Each face has its own normal and covers the full texture.
    auto face = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
        const auto normal = glm::normalize(glm::cross(b - a, c - a));
        vertices.insert(vertices.end(), {
            {a, normal, {0, 0}}, {b, normal, {1, 0}}, {c, normal, {1, 1}},
            {a, normal, {0, 0}}, {c, normal, {1, 1}}, {d, normal, {0, 1}}
        });
    };

    face({-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1}); // front
    face({ 1,-1,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1}); // back
    face({ 1,-1, 1}, { 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1}); // right
    face({-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}, {-1, 1,-1}); // left
    face({-1, 1, 1}, { 1, 1, 1}, { 1, 1,-1}, {-1, 1,-1}); // top
    face({-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1}); // bottom
    return vertices;
}

static void uploadLights(const Shader& shader, std::span<const Light> lights) {
    if (lights.size() > maxLights)
        throw std::runtime_error("Too many lights for basic.frag");

    shader.setUniform(5, static_cast<int>(lights.size())); // light count
                                                           
    int uniformPos = 7;
    for (size_t i = 0; i < lights.size(); ++i) {
        const Light& light = lights[i];
        shader.setUniform(uniformPos, static_cast<int>(light.type)); // light type
        uniformPos ++;
        shader.setUniform(uniformPos, light.color * light.intensity);
        uniformPos ++;

        if (light.type != LightType::Directional){
            shader.setUniform(uniformPos, light.position);
        }
        uniformPos ++;
        if (light.type != LightType::Point) {
            if (glm::length(light.direction) == 0.0f)
                throw std::runtime_error("Light direction cannot be zero");
            shader.setUniform(uniformPos, glm::normalize(light.direction));
        }
        uniformPos ++;
        if (light.type == LightType::Spot) {
            if (light.innerAngle < 0 || light.innerAngle >= light.outerAngle || light.outerAngle > 90)
                throw std::runtime_error("Spotlight requires 0 <= inner angle < outer angle <= 90");
            shader.setUniform(uniformPos, std::cos(glm::radians(light.innerAngle)));
            uniformPos ++;
            shader.setUniform(uniformPos, std::cos(glm::radians(light.outerAngle)));
            uniformPos ++;
        }else{
            uniformPos += 2;
        }
    }
}

static void drawIndividual(const Shader& shader, std::span<const SceneObject> objects) {
    const Mesh* currentMesh = nullptr;
    const Material* currentMaterial = nullptr;
    for (const auto& object : objects) {
        if (object.getMaterial() != currentMaterial) {
            currentMaterial = object.getMaterial();
            currentMaterial->bind(shader);
        }
        if (object.getMesh() != currentMesh) {
            currentMesh = object.getMesh();
            currentMesh->bind();
        }
        object.draw(shader);
    }
}

static void drawInstanced(const Shader& shader, std::span<const SceneObject> objects,
                          std::vector<RenderBatch>& batches) {
    for (auto& batch : batches)
        batch.clear();

    for (const auto& object : objects) {
        const auto& mesh = *object.getMesh();
        const auto& material = *object.getMaterial();
        auto it = std::find_if(batches.begin(), batches.end(), [&](const RenderBatch& batch) {
            return batch.matches(mesh, material);
        });
        auto& batch = it == batches.end() ? batches.emplace_back(mesh, material) : *it;
        batch.addModelMatrix(object.transform.modelMatrix());
    }

    for (auto& batch : batches)
        batch.draw(shader);
}

static void render(GLFWwindow* window) {
    Shader shader(MONTE_ROOT "/shaders/basic.vert", MONTE_ROOT "/shaders/basic.frag");
    Material crateMaterial{
        .diffuse = Texture(MONTE_ROOT "/assets/container2.png"),
        .specular = Texture(MONTE_ROOT "/assets/container2_specular.png", Texture::ColorSpace::Linear),
    };
    Mesh cube(cubeVertices());
    auto objects = CubeGrid{}.create(cube, crateMaterial);
    std::vector<RenderBatch> batches;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_FRAMEBUFFER_SRGB);
    glClearColor(0.012f, 0.018f, 0.03f, 1.0f);

    Camera camera({3.0f, 2.3f, 4.5f}, glm::vec3(0));
    DebugUI ui(window);
    std::vector<Light> lights = {
        {.type = LightType::Directional, .intensity = 0.45f, .direction = {-1, -2, -1}},
        {.type = LightType::Point, .color = {1.0f, 0.48f, 0.22f},
         .intensity = 1.4f, .position = {-2, 1, 2}},
        {.type = LightType::Point, .color = {0.2f, 0.5f, 1.0f},
         .intensity = 1.5f, .position = {3, 0, -1}},
        {.type = LightType::Spot, .position = {0, 1, 4}, .direction = {0, -1, -3},
         .innerAngle = 7.0f, .outerAngle = 14.0f},
    };
    shader.use();
    uploadLights(shader, lights);

    double lastTime = glfwGetTime();
    double lastX = 0, lastY = 0;
    bool looking = false;
    while (!glfwWindowShouldClose(window)) {
        const double frameStart = glfwGetTime();
        glfwPollEvents();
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

        if (ui.beginFrame(lights, objects, cube, crateMaterial))
            uploadLights(shader, lights);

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

        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const float aspect = static_cast<float>(width) / height;
        shader.setUniform(6, camera.position());
        const auto view = camera.view();
        const auto projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
        shader.setUniform(1, view);
        shader.setUniform(2, projection);

        for (auto& object : objects) {
            if (object.autoRotate)
                object.transform.rotate({0.0f, 0.5f, 0.0f}, deltaTime);
        }

        shader.setUniform(103, ui.instancingEnabled());
        if (ui.instancingEnabled())
            drawInstanced(shader, objects, batches);
        else
            drawIndividual(shader, objects);

        ui.drawLightMarkers(lights, projection * view);
        ui.render(frameStart);
        glfwSwapBuffers(window);
    }
}

static void run() {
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
    glfwSwapInterval(1);
    render(window.get());
}

int main() {
    glfwSetErrorCallback([](int, const char* message) { std::cerr << message << '\n'; });
    if (!glfwInit())
        return 1;

    try {
        run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        glfwTerminate();
        return 1;
    }
    glfwTerminate();
}
