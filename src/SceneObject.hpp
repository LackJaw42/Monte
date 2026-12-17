#pragma once

#include "Transform.hpp"
#include "Material.hpp"
#include "Mesh.hpp"
#include "Shader.hpp"

class SceneObject {
public:
    // The mesh and material must outlive the object.
    SceneObject(const Mesh& mesh, const Material& material);

    Transform transform;
    void draw(const Shader& shader) const;

private:
    const Mesh& mesh_;
    const Material& material_;
};

inline SceneObject::SceneObject(const Mesh& mesh, const Material& material)
    : mesh_(mesh), material_(material) {}

inline void SceneObject::draw(const Shader& shader) const {
    shader.setMat4("model", transform.modelMatrix());
    shader.setFloat("shininess", material_.shininess);
    shader.setFloat("specularStrength", material_.specularStrength);
    material_.diffuse.bind(0);
    material_.specular.bind(1);
    mesh_.draw();
}
