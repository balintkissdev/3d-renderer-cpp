#include "gl_skybox.hpp"

#include "gl_shader.hpp"
#include "utils.hpp"

// clang-format off
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
// clang-format on

#include <array>
#include <cstdint>
#include <utility>

namespace fs = std::filesystem;

GLSkybox::GLSkybox()
    : m_shader{nullptr}
    , m_textureID{0}
    , m_emptyVertexArray{0}
{
}

GLSkybox::GLSkybox(GLSkybox&& other) noexcept
    : m_shader{std::exchange(other.m_shader, nullptr)}
    , m_textureID{std::exchange(other.m_textureID, 0)}
    , m_emptyVertexArray{std::exchange(other.m_emptyVertexArray, 0)}
{
}

GLSkybox& GLSkybox::operator=(GLSkybox&& other) noexcept
{
    std::swap(m_shader, other.m_shader);
    std::swap(m_textureID, other.m_textureID);
    std::swap(m_emptyVertexArray, other.m_emptyVertexArray);
    return *this;
}

GLSkybox::~GLSkybox()
{
    cleanup();
}

void GLSkybox::cleanup()
{
    // Existing 0s are silently ignored
    glDeleteTextures(1, &m_textureID);
    glDeleteVertexArrays(1, &m_emptyVertexArray);
    m_shader = nullptr;
    m_textureID = 0;
    m_emptyVertexArray = 0;
}

void GLSkybox::draw(const glm::mat4& projection, const glm::mat4& view)
{
    assert(m_shader);

    // Skybox needs to be drawn at the end of the rendering pipeline for
    // efficiency, not the other way around before objects (like in
    // Painter's Algorithm).
    //
    // Allow skybox pixel depths to pass depth test even when depth buffer
    // is filled with maximum 1.0 depth values. Everything drawn before
    // skybox will be displayed in front of skybox.
    glDepthFunc(GL_LEQUAL);
    m_shader->use();
    glBindVertexArray(m_emptyVertexArray);

    // Skybox texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_textureID);

    // Remove camera position transformations by clearing out column 4 to get
    // rotation of the view matrix.
    glm::mat4 viewRotation = view;
    viewRotation[3] = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    const glm::mat4 inverseViewProjection
        = glm::inverse(projection * viewRotation);

    // Transfer uniforms
    m_shader->setUniform("u_inverseViewProjection", inverseViewProjection);
    constexpr int textureUnit = 0;
    m_shader->setUniform("u_skyboxTexture", textureUnit);

    glDrawArrays(GL_TRIANGLE_STRIP, 0, 3);
    glDepthFunc(GL_LESS);  // Reset depth testing to default
}

GLSkyboxBuilder& GLSkyboxBuilder::setShader(GLShader& shader)
{
    m_shader = &shader;
    return *this;
}

GLSkyboxBuilder& GLSkyboxBuilder::setRight(const fs::path& rightFacePath)
{
    m_rightFacePath = rightFacePath;
    return *this;
}

GLSkyboxBuilder& GLSkyboxBuilder::setLeft(const fs::path& leftFacePath)
{
    m_leftFacePath = leftFacePath;
    return *this;
}

GLSkyboxBuilder& GLSkyboxBuilder::setTop(const fs::path& topFacePath)
{
    m_topFacePath = topFacePath;
    return *this;
}

GLSkyboxBuilder& GLSkyboxBuilder::setBottom(const fs::path& bottomFacePath)
{
    m_bottomFacePath = bottomFacePath;
    return *this;
}

GLSkyboxBuilder& GLSkyboxBuilder::setFront(const fs::path& frontFacePath)
{
    m_frontFacePath = frontFacePath;
    return *this;
}

GLSkyboxBuilder& GLSkyboxBuilder::setBack(const fs::path& backFacePath)
{
    m_backFacePath = backFacePath;
    return *this;
}

std::optional<GLSkybox> GLSkyboxBuilder::build()
{
    GLSkybox skybox;

#ifndef __EMSCRIPTEN__
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
#endif

    // Texture faces
    glGenTextures(1, &skybox.m_textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.m_textureID);
    const std::array textureFacePaths{m_rightFacePath,
                                      m_leftFacePath,
                                      m_topFacePath,
                                      m_bottomFacePath,
                                      m_frontFacePath,
                                      m_backFacePath};
    for (size_t i = 0; i < textureFacePaths.size(); ++i)
    {
        int width, height, channelCount;
        stbi_uc* imageData = stbi_load(textureFacePaths[i].string().c_str(),
                                       &width,
                                       &height,
                                       &channelCount,
                                       STBI_rgb);
        if (!imageData)
        {
            utils::showErrorMessage("unable to load skybox texture from",
                                    textureFacePaths[i]);
            return std::nullopt;
        }

        glTexImage2D(static_cast<GLenum>(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i),
                     0,
                     GL_SRGB8,
                     width,
                     height,
                     0,
                     GL_RGB,
                     GL_UNSIGNED_BYTE,
                     imageData);
        stbi_image_free(imageData);
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glGenVertexArrays(1, &skybox.m_emptyVertexArray);

    skybox.m_shader = m_shader;

    return skybox;
}

