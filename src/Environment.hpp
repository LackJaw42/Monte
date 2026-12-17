#pragma once

#include "Shader.hpp"
#include <stb_image.h>
#include <algorithm>
#include <bit>
#include <memory>
#include <stdexcept>

class Environment {
public:
    explicit Environment(const char* path);
    ~Environment() {
        glDeleteVertexArrays(1, &skyVao_);
        glDeleteTextures(1, &diffuse_);
        glDeleteTextures(1, &specular_);
        glDeleteTextures(1, &brdf_);
    }
    Environment(const Environment&) = delete;
    Environment& operator=(const Environment&) = delete;

    void bind() const {
        glBindTextureUnit(5, diffuse_);
        glBindTextureUnit(6, specular_);
        glBindTextureUnit(7, brdf_);
    }

    void drawSkybox(const glm::mat4& skyViewProjection, float brightness) const {
        skyShader_.use();
        skyShader_.setUniform(0, glm::inverse(skyViewProjection));
        skyShader_.setUniform(1, brightness);
        glBindVertexArray(skyVao_);
        // Only pixels still at the cleared depth should receive the sky.
        glDepthFunc(GL_LEQUAL);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glDepthFunc(GL_LESS);
    }

private:
    Shader skyShader_{MONTE_ROOT "/shaders/skybox.vert", MONTE_ROOT "/shaders/skybox.frag"};
    GLuint skyVao_;
    GLuint diffuse_, specular_, brdf_;

    static GLuint makeMap(GLenum target, GLenum format, int size, int levels) {
        GLuint id;
        glCreateTextures(target, 1, &id);
        glTextureStorage2D(id, levels, format, size, size);
        glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTextureParameteri(id, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        return id;
    }
};

inline Environment::Environment(const char* path) {
    Shader bake(MONTE_ROOT "/shaders/ibl.comp");
    int width, height;
    stbi_set_flip_vertically_on_load(false);
    std::unique_ptr<float, decltype(&stbi_image_free)> pixels(
        stbi_loadf(path, &width, &height, nullptr, STBI_rgb), stbi_image_free);
    if (!pixels)
        throw std::runtime_error(std::string("Cannot load HDR environment: ") + path);

    // Core profile requires a VAO even when the shader generates the vertices.
    glCreateVertexArrays(1, &skyVao_);
    GLuint panorama;
    glCreateTextures(GL_TEXTURE_2D, 1, &panorama);
    const int levels = std::bit_width(static_cast<unsigned>(std::max(width, height)));
    glTextureStorage2D(panorama, levels, GL_RGB16F, width, height);
    glTextureSubImage2D(panorama, 0, 0, 0, width, height, GL_RGB, GL_FLOAT, pixels.get());
    glTextureParameteri(panorama, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenerateTextureMipmap(panorama);
    glBindTextureUnit(0, panorama);

    constexpr int diffuseSize = 32, specularSize = 256, specularLevels = 7, lutSize = 256;
    diffuse_ = makeMap(GL_TEXTURE_CUBE_MAP, GL_RGBA16F, diffuseSize, 1);
    specular_ = makeMap(GL_TEXTURE_CUBE_MAP, GL_RGBA16F, specularSize, specularLevels);
    brdf_ = makeMap(GL_TEXTURE_2D, GL_RG16F, lutSize, 1);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    bake.use();
    auto bakeCube = [&](GLuint map, int size, int mip) {
        glBindImageTexture(0, map, mip, GL_TRUE, 0, GL_WRITE_ONLY, GL_RGBA16F);
        glDispatchCompute((size + 7) / 8, (size + 7) / 8, 6);
    };
    glBindImageTexture(1, brdf_, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RG16F);
    bake.setUniform(0, 0); // Diffuse irradiance divided by pi
    bakeCube(diffuse_, diffuseSize, 0);
    bake.setUniform(0, 1); // One roughness per mip
    for (int mip = 0; mip < specularLevels; ++mip) {
        bake.setUniform(1, float(mip) / (specularLevels - 1));
        bakeCube(specular_, specularSize >> mip, mip);
    }
    bake.setUniform(0, 2); // Integrated specular BRDF
    glDispatchCompute(lutSize / 8, lutSize / 8, 1);
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);
    glUseProgram(0);
    glDeleteTextures(1, &panorama);
}
