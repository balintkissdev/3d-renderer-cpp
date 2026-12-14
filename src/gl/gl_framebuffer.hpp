#ifndef GL_FRAMEBUFFER_HPP_
#define GL_FRAMEBUFFER_HPP_

#include "utils.hpp"

#ifdef __EMSCRIPTEN__
#include "glad/gles2.h"
#else
#include "glad/gl.h"
#endif

class GLShader;

class GLFrameBuffer
{
public:
    DISABLE_COPY(GLFrameBuffer)
    GLFrameBuffer();
    ~GLFrameBuffer();

    void init(GLShader& postFXShader);
    void use() const;
    void draw();

private:
    GLShader* m_shader;
    // Even if no vertex and index buffer is used, binding an empty Vertex
    // Attribute Array is mandatory anyway.
    GLuint m_emptyVertexArray;
    GLuint m_frameBuffer;
    GLuint m_renderTexture;
    GLuint m_renderBuffer;
};

#endif
