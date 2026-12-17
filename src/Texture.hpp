#pragma once

#include <glad/gl.h>
#include <stb_image.h>
#include <algorithm>
#include <bit>
#include <memory>
#include <stdexcept>
#include <string>

class Texture {
public:
    enum class ColorSpace { SRGB, Linear };

    explicit Texture(const char* path, ColorSpace space = ColorSpace::SRGB);
    ~Texture();
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    void bind(GLuint unit) const;

private:
    GLuint id_;
};

inline Texture::Texture(const char* path, ColorSpace space) {
    int width, height;
    stbi_set_flip_vertically_on_load(true);
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load(path, &width, &height, nullptr, STBI_rgb_alpha), stbi_image_free);
    if (!pixels)
        throw std::runtime_error(std::string("Cannot load texture: ") + path);

    const int levels = std::bit_width(static_cast<unsigned>(std::max(width, height)));

    glCreateTextures(GL_TEXTURE_2D, 1, &id_);
    const GLenum format = space == ColorSpace::SRGB ? GL_SRGB8_ALPHA8 : GL_RGBA8;
    glTextureStorage2D(id_, levels, format, width, height);
    glTextureSubImage2D(id_, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.get());
    glGenerateTextureMipmap(id_);
    glTextureParameteri(id_, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(id_, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

inline Texture::~Texture() {
    glDeleteTextures(1, &id_);
}

inline void Texture::bind(GLuint unit) const {
    glBindTextureUnit(unit, id_);
}
