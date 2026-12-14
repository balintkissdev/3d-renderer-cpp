#include "gl_framebuffer.hpp"

#include "gl_model.hpp"
#include "gl_shader.hpp"
#include "globals.hpp"

GLFrameBuffer::GLFrameBuffer()
    : m_shader{nullptr}
    , m_emptyVertexArray{0}
    , m_frameBuffer{0}
    , m_renderTexture{0}
    , m_renderBuffer{0}
{
}

GLFrameBuffer::~GLFrameBuffer()
{
    glDeleteRenderbuffers(1, &m_renderBuffer);
    glDeleteTextures(1, &m_renderTexture);
    glDeleteFramebuffers(1, &m_frameBuffer);
    glDeleteVertexArrays(1, &m_emptyVertexArray);
}

void GLFrameBuffer::init(GLShader& shader)
{
    // Vertex array
    glGenVertexArrays(1, &m_emptyVertexArray);
    glBindVertexArray(m_emptyVertexArray);

    m_shader = &shader;
    m_shader->use();
    m_shader->setUniform("u_texture", 0);

    // Frame buffer
    glGenFramebuffers(1, &m_frameBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuffer);

    // Render texture
    glGenTextures(1, &m_renderTexture);
    glBindTexture(GL_TEXTURE_2D, m_renderTexture);
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_RGB,
                 WINDOW_WIDTH,
                 WINDOW_HEIGHT,
                 0,
                 GL_RGB,
                 GL_UNSIGNED_BYTE,
                 nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER,
                           GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D,
                           m_renderTexture,
                           0);

    // Render buffer
    glGenRenderbuffers(1, &m_renderBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, m_renderBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER,
                          GL_DEPTH24_STENCIL8,
                          WINDOW_WIDTH,
                          WINDOW_HEIGHT);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,
                              GL_DEPTH_STENCIL_ATTACHMENT,
                              GL_RENDERBUFFER,
                              m_renderBuffer);

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void GLFrameBuffer::use() const
{
    glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuffer);
}

void GLFrameBuffer::draw()
{
    assert(m_shader);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    m_shader->use();
    glBindVertexArray(m_emptyVertexArray);
    glBindTexture(GL_TEXTURE_2D, m_renderTexture);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
