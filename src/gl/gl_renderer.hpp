#ifndef GL_RENDERER_HPP_
#define GL_RENDERER_HPP_

#include "gl_framebuffer.hpp"
#include "gl_model.hpp"
#include "gl_shader.hpp"
#include "gl_skybox.hpp"
#include "renderer.hpp"
#include "utils.hpp"

#include "glm/mat4x4.hpp"

#include <vector>

class Camera;
class GLSkybox;
class GLModel;
class Scene;
class Window;
struct DrawProperties;
struct GLFWwindow;

class GLRenderer : public Renderer
{
public:
    GLRenderer(Window& window,
               const DrawProperties& drawProps,
               const Camera& camera
#ifndef __EMSCRIPTEN__
               ,
               const RenderingAPI renderingAPI
#endif
    );
    DISABLE_COPY_AND_MOVE(GLRenderer)

    bool init() final;
    void initImGuiBackend() final;
    void cleanup() final;
    void draw(const Scene& scene) final;
    void setVSyncEnabled(const bool vsyncEnabled) final;

private:
    enum class ShaderInstance : uint8_t
    {
        Gouraud,
        Phong,
        BlinnPhong,
        Skybox,
        FrameBuffer,

        Count,
    };

#ifndef __EMSCRIPTEN__
    RenderingAPI m_glVersionAPI;
    bool m_gammaCorrectionEnabled;
#endif
    glm::mat4 m_view;
    glm::mat4 m_projection;

    std::vector<GLShader> m_shaders;
    std::vector<GLModel> m_models;
    GLSkybox m_skybox;

    GLFrameBuffer m_sceneBuffer;

    bool loadShaders();
    bool loadAssets();
    void drawScene(const Scene& scene);
    void drawModels(const Scene& scene);
    void drawGUI();
    void screenshot();

    enum class ColorSpace : uint8_t
    {
        Linear,
        sRGB,
    };
    void setColorSpace(const ColorSpace colorSpace);
};

#endif

