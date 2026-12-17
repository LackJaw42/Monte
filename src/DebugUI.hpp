#pragma once

#include "CubeGrid.hpp"
#include "Light.hpp"
#include "Material.hpp"
#include "SceneObject.hpp"

#include <glad/gl.h>
#include <vector>
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <stdexcept>
#include <string>

class DebugUI {
public:
    explicit DebugUI(GLFWwindow* window);
    ~DebugUI();
    DebugUI(const DebugUI&) = delete;
    DebugUI& operator=(const DebugUI&) = delete;

    // Returns true when lights changed.
    bool beginFrame(std::vector<Light>& lights, std::vector<SceneObject>& objects,
                    const Mesh& cube, Material& material);
    void drawLightMarkers(const std::vector<Light>& lights, const glm::mat4& viewProjection) const;
    bool instancingEnabled() const { return instancing_; }
    bool wantsMouse() const;
    bool wantsKeyboard() const;
    void render(double frameStart);

private:
    bool editLights(std::vector<Light>& lights);

    void editObjects(std::vector<SceneObject>& objects, const Mesh& cube, const Material& material);

    bool instancing_ = true;
    int selectedObject_ = 0;
    CubeGrid grid_;
    int selectedLight_ = 0;
    int newType_ = static_cast<int>(LightType::Point);
    GLuint timer_ = 0;
    bool pending_ = false;
    double cpuMs_ = 0;
    double gpuMs_ = 0;
};

inline DebugUI::DebugUI(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true)) {
        ImGui::DestroyContext();
        throw std::runtime_error("ImGui GLFW initialization failed");
    }
    if (!ImGui_ImplOpenGL3_Init("#version 460 core")) {
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        throw std::runtime_error("ImGui OpenGL initialization failed");
    }
    glGenQueries(1, &timer_);
}

inline DebugUI::~DebugUI() {
    glDeleteQueries(1, &timer_);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

inline bool DebugUI::wantsMouse() const {
    return ImGui::GetIO().WantCaptureMouse;
}

inline bool DebugUI::wantsKeyboard() const {
    return ImGui::GetIO().WantCaptureKeyboard;
}

inline bool DebugUI::editLights(std::vector<Light>& lights) {
    static const char* types[] = {"Directional", "Point", "Spot"};
    bool changed = false;
    ImGui::SeparatorText("Lights");
    ImGui::BeginDisabled(lights.size() >= maxLights);
    ImGui::SetNextItemWidth(150);
    ImGui::Combo("##type", &newType_, types, IM_ARRAYSIZE(types));
    ImGui::SameLine();
    if (ImGui::Button("Add light")) {
        lights.push_back({.type = static_cast<LightType>(newType_),
                          .position = {0, 2, 3}, .direction = {0, -2, -3}});
        selectedLight_ = static_cast<int>(lights.size()) - 1;
        changed = true;
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::TextDisabled("%zu/%zu", lights.size(), maxLights);
    if (lights.empty())
        return false;

    auto label = [&](int i) {
        return std::to_string(i + 1) + "  " + types[static_cast<int>(lights[i].type)];
    };
    if (ImGui::BeginCombo("Light", label(selectedLight_).c_str())) {
        for (int i = 0; i < static_cast<int>(lights.size()); ++i) {
            if (ImGui::Selectable(label(i).c_str(), selectedLight_ == i))
                selectedLight_ = i;
        }
        ImGui::EndCombo();
    }

    if (ImGui::Button("Delete light")) {
        lights.erase(lights.begin() + selectedLight_);
        if (selectedLight_ > 0 && selectedLight_ == static_cast<int>(lights.size()))
            --selectedLight_;
        return true;
    }

    Light& light = lights[selectedLight_];
    if (light.type != LightType::Directional)
        changed |= ImGui::DragFloat3("Position", glm::value_ptr(light.position), 0.02f);
    if (light.type != LightType::Point) {
        auto direction = light.direction;
        if (ImGui::DragFloat3("Direction", glm::value_ptr(direction), 0.01f)
            && glm::length(direction) > 0.0f) {
            light.direction = direction;
            changed = true;
        }
    }
    changed |= ImGui::ColorEdit3("Color", glm::value_ptr(light.color));
    return changed;
}

inline void DebugUI::editObjects(std::vector<SceneObject>& objects, const Mesh& cube,
                                 const Material& material) {
    ImGui::SeparatorText("Objects");
    if (ImGui::Button("Add cube")) {
        glm::vec3 position{0.0f};
        if (!objects.empty())
            position = objects[selectedObject_].transform.getPosition() + glm::vec3(2.5f, 0, 0);
        objects.emplace_back(cube, material).transform.setPosition(position);
        selectedObject_ = static_cast<int>(objects.size()) - 1;
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(objects.empty());
    if (ImGui::Button("Delete cube")) {
        objects.erase(objects.begin() + selectedObject_);
        if (selectedObject_ > 0 && selectedObject_ == static_cast<int>(objects.size()))
            --selectedObject_;
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::TextDisabled("%zu cubes", objects.size());

    if (!objects.empty()) {
        auto label = [](int index) { return "Cube " + std::to_string(index + 1); };
        if (ImGui::BeginCombo("Object", label(selectedObject_).c_str())) {
            for (int i = 0; i < static_cast<int>(objects.size()); ++i) {
                if (ImGui::Selectable(label(i).c_str(), i == selectedObject_))
                    selectedObject_ = i;
                if (i == selectedObject_)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        auto& object = objects[selectedObject_];
        auto& transform = object.transform;
        auto position = transform.getPosition();
        if (ImGui::DragFloat3("Position##cube", glm::value_ptr(position), 0.02f))
            transform.setPosition(position);

        auto degrees = glm::degrees(transform.getRotation());
        if (ImGui::DragFloat3("Rotation (deg)", glm::value_ptr(degrees), 0.5f)) {
            transform.setRotation(glm::radians(degrees));
            object.autoRotate = false;
        }

        auto scale = transform.getScale();
        if (ImGui::DragFloat3("Scale", glm::value_ptr(scale), 0.01f,
                              0.01f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp))
            transform.setScale(scale);
        ImGui::Checkbox("Auto rotate", &object.autoRotate);
    }

    ImGui::SeparatorText("Cube grid");
    ImGui::DragInt2("Columns / rows", grid_.size, 1.0f, 1, 100, "%d", ImGuiSliderFlags_AlwaysClamp);
    ImGui::DragFloat("Spacing", &grid_.spacing, 0.05f, 2.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::Button("Replace cubes with grid")) {
        objects = grid_.create(cube, material);
        selectedObject_ = 0;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("%d cubes", grid_.size[0] * grid_.size[1]);
}

inline bool DebugUI::beginFrame(std::vector<Light>& lights, std::vector<SceneObject>& objects,
                                const Mesh& cube, Material& material) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Keep the last result if the GPU is still working on the previous sample.
    if (pending_) {
        GLint ready;
        glGetQueryObjectiv(timer_, GL_QUERY_RESULT_AVAILABLE, &ready);
        if (ready) {
            GLuint64 ns;
            glGetQueryObjectui64v(timer_, GL_QUERY_RESULT, &ns);
            gpuMs_ = ns / 1e6;
            pending_ = false;
        }
    }

    ImGui::SetNextWindowPos({16, 16}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({340, 0});
    bool changed = false;
    if (ImGui::Begin("Monte", nullptr, ImGuiWindowFlags_NoResize)) {
        ImGui::Text("%.0f FPS    CPU %.2f ms    GPU %.3f ms",
                    ImGui::GetIO().Framerate, cpuMs_, gpuMs_);
        ImGui::Checkbox("Instanced rendering", &instancing_);
        editObjects(objects, cube, material);
        changed = editLights(lights);
        ImGui::SeparatorText("Shared material");
        ImGui::PushItemWidth(180);
        ImGui::SliderFloat("Shininess", &material.shininess, 1.0f, 256.0f,
                           "%.0f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SliderFloat("Specular strength", &material.specularStrength, 0.0f, 2.0f,
                           "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::PopItemWidth();
    }
    ImGui::End();

    if (!pending_)
        glBeginQuery(GL_TIME_ELAPSED, timer_);
    return changed;
}

inline void DebugUI::drawLightMarkers(const std::vector<Light>& lights, const glm::mat4& viewProjection) const {
    auto* draw = ImGui::GetBackgroundDrawList();
    const ImVec2 size = ImGui::GetIO().DisplaySize;
    auto project = [&](glm::vec3 point, ImVec2& screen) {
        const glm::vec4 clip = viewProjection * glm::vec4(point, 1.0f);
        if (clip.w <= 0 || clip.z < -clip.w || clip.z > clip.w)
            return false;
        screen = {(1 + clip.x / clip.w) * size.x * 0.5f,
                  (1 - clip.y / clip.w) * size.y * 0.5f};
        return true;
    };

    for (int i = 0; i < static_cast<int>(lights.size()); ++i) {
        const auto& light = lights[i];
        const auto color = ImGui::ColorConvertFloat4ToU32(
            {light.color.r, light.color.g, light.color.b, 1.0f});
        const bool directional = light.type == LightType::Directional;
        // Directional lights have no position. Anchor their arrows relative to the origin.
        const glm::vec3 start = directional ? -2.0f * glm::normalize(light.direction) : light.position;
        ImVec2 center;
        if (!project(start, center))
            continue;

        if (light.type != LightType::Point) {
            ImVec2 tip;
            if (project(start + 0.6f * glm::normalize(light.direction), tip)) {
                const glm::vec2 delta{tip.x - center.x, tip.y - center.y};
                if (glm::length(delta) > 12.0f) {
                    const auto axis = glm::normalize(delta);
                    const glm::vec2 side{-axis.y, axis.x};
                    const auto base = glm::vec2(tip.x, tip.y) - axis * 9.0f;
                    draw->AddLine(center, tip, color, 2.0f);
                    draw->AddTriangleFilled(tip, {base.x + side.x * 5, base.y + side.y * 5},
                                           {base.x - side.x * 5, base.y - side.y * 5}, color);
                }
            }
        }
        if (!directional) {
            draw->AddCircleFilled(center, 7, IM_COL32_BLACK);
            draw->AddCircleFilled(center, 5, color);
        }
        if (i == selectedLight_)
            draw->AddCircle(center, 10, IM_COL32_WHITE, 0, 2);
        const auto number = std::to_string(i + 1);
        draw->AddText({center.x + 14, center.y - 6}, IM_COL32_BLACK, number.c_str());
        draw->AddText({center.x + 13, center.y - 7}, IM_COL32_WHITE, number.c_str());
    }
}

inline void DebugUI::render(double frameStart) {
    ImGui::Render();
    // ImGui supplies display-space colors. The scene uses linear lighting.
    glDisable(GL_FRAMEBUFFER_SRGB);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glEnable(GL_FRAMEBUFFER_SRGB);
    if (!pending_) {
        glEndQuery(GL_TIME_ELAPSED);
        pending_ = true;
    }
    cpuMs_ = (glfwGetTime() - frameStart) * 1000.0;
}
