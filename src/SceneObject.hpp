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
    bool autoRotate = false;
    void draw(const Shader& shader) const;
    void bind(const Shader& shader) const;
    const Material* getMaterial() const;
    const Mesh* getMesh() const;

private:
    const Mesh* mesh_;
    const Material* material_;
};

inline SceneObject::SceneObject(const Mesh& mesh, const Material& material)
    : mesh_(&mesh), material_(&material) {}

inline void SceneObject::bind(const Shader& shader) const{
    shader.setFloat(3, material_->shininess);
    shader.setFloat(4, material_->specularStrength);
    material_->diffuse.bind(0);
    material_->specular.bind(1);
}

inline void SceneObject::draw(const Shader& shader) const {
    shader.setMat4(0, transform.modelMatrix());
    mesh_->draw();
}


inline const Material* SceneObject::getMaterial() const{
    return material_;
}

inline const Mesh* SceneObject::getMesh() const{
    return mesh_;
}
