#pragma once

#include "Mesh.hpp"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <stdexcept>
#include <vector>

// One static mesh. Bake the glTF node transform before computing local bounds.
inline Mesh loadMesh(const char* path) {
    Assimp::Importer importer;
    // Undo Assimp's glTF UV flip to match the original top-down image rows.
    const auto* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs |
                                               aiProcess_JoinIdenticalVertices |
                                               aiProcess_CalcTangentSpace | aiProcess_PreTransformVertices);
    if (!scene)
        throw std::runtime_error(importer.GetErrorString());
    if (scene->mNumMeshes != 1)
        throw std::runtime_error("Expected one mesh");

    const auto& mesh = *scene->mMeshes[0];
    if (!mesh.HasNormals() || !mesh.HasTextureCoords(0) || !mesh.HasTangentsAndBitangents())
        throw std::runtime_error("PBR mesh needs normals, UVs and tangents");

    std::vector<Mesh::Vertex> vertices;
    vertices.reserve(mesh.mNumVertices);
    auto vec = [](aiVector3D v) { return glm::vec3(v.x, v.y, v.z); };
    for (unsigned i = 0; i < mesh.mNumVertices; ++i) {
        const auto n = vec(mesh.mNormals[i]);
        const auto t = vec(mesh.mTangents[i]);
        const auto b = vec(mesh.mBitangents[i]);
        const float sign = glm::dot(glm::cross(n, t), b) < 0 ? -1.0f : 1.0f;
        const auto uv = mesh.mTextureCoords[0][i];
        vertices.push_back({vec(mesh.mVertices[i]), n, {uv.x, uv.y}, {t, sign}});
    }

    std::vector<GLuint> indices;
    indices.reserve(mesh.mNumFaces * 3);
    for (unsigned i = 0; i < mesh.mNumFaces; ++i) {
        const auto& face = mesh.mFaces[i];
        if (face.mNumIndices != 3)
            throw std::runtime_error("Expected triangles");
        indices.insert(indices.end(), face.mIndices, face.mIndices + 3);
    }
    return Mesh(vertices, indices);
}
