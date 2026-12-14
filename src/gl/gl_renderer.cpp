#include "gl_renderer.hpp"

#include "camera.hpp"
#include "drawproperties.hpp"
#include "gl_model.hpp"
#include "gl_skybox.hpp"
#include "globals.hpp"
#include "scene.hpp"
#include "utils.hpp"
#include "window.hpp"

#include "glm/glm.hpp"
#include "glm/gtc/color_space.hpp"
#include "glm/gtc/quaternion.hpp"

#ifdef WINDOW_PLATFORM_WIN32
#include "imgui_impl_win32.h"
#elifdef WINDOW_PLATFORM_GLFW
#include "imgui_impl_glfw.h"
#endif

#include "imgui_impl_opengl3.h"

#ifdef __EMSCRIPTEN__
#include "glad/gles2.h"
#else
#include "glad/gl.h"
#include "stb_image_write.h"
#endif

#include <filesystem>

namespace fs = std::filesystem;

// TODO: This preprocessor soup is getting ludicrous
GLRenderer::GLRenderer(Window& window,
                       const DrawProperties& drawProps,
                       const Camera& camera
#ifndef __EMSCRIPTEN__
                       ,
                       const RenderingAPI renderingAPI
#endif
                       )
    : Renderer{window, drawProps, camera}
#ifndef __EMSCRIPTEN__
    , m_glVersionAPI{renderingAPI}
    , m_gammaCorrectionEnabled{true}
#endif
{
#ifndef __EMSCRIPTEN__
    assert(m_glVersionAPI != RenderingAPI::Direct3D12);
#endif
    m_models.reserve(3);
}

bool GLRenderer::init()
{
    if (!loadShaders() || !loadAssets())
    {
        return false;
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    m_sceneBuffer.init(
        m_shaders[static_cast<size_t>(ShaderInstance::FrameBuffer)]);
#ifndef __EMSCRIPTEN__
    setVSyncEnabled(m_drawProps.vsyncEnabled);
#endif
    return true;
}

bool GLRenderer::loadShaders()
{
    const std::array<GLShader::Params,
                     static_cast<size_t>(ShaderInstance::Count)>
        shaderPermutations{{
            {
                .vertexShaderName = "gouraud",
                .fragmentShaderName = "gouraud",
                .includeBaseName = "classic_ads",
                .defines = {},
            },
            {
                .vertexShaderName = "phong",
                .fragmentShaderName = "phong",
                .includeBaseName = "classic_ads",
                .defines = {},
            },
            {
                .vertexShaderName = "phong",
                .fragmentShaderName = "phong",
                .includeBaseName = "classic_ads",
                .defines = {"BLINN_PHONG"},
            },
            {
                .vertexShaderName = "skybox",
                .fragmentShaderName = "skybox",
                .includeBaseName = {},
                .defines = {},
            },
            {
                .vertexShaderName = "framebuffer",
#ifdef __EMSCRIPTEN__
                .fragmentShaderName = "gamma_correction",
#else
                .fragmentShaderName = "texture",
#endif
                .includeBaseName = {},
                .defines = {},
            },
        }};
    for (const GLShader::Params& p : shaderPermutations)
    {
        std::optional<GLShader> shader = GLShader::createFromFile(p
#ifndef __EMSCRIPTEN__
                                                                  ,
                                                                  m_glVersionAPI
#endif
        );
        if (!shader)
        {
            utils::showErrorMessage("unable to compile " + p.vertexShaderName
                                    + '|' + p.fragmentShaderName);
            return false;
        }

        m_shaders.emplace_back(std::move(shader.value()));
    }

    return true;
}

bool GLRenderer::loadAssets()
{
    std::optional<GLSkybox> skybox
        = GLSkyboxBuilder()
              .setShader(m_shaders[static_cast<size_t>(ShaderInstance::Skybox)])
              .setRight("assets/skybox/right.jpg")
              .setLeft("assets/skybox/left.jpg")
              .setTop("assets/skybox/top.jpg")
              .setBottom("assets/skybox/bottom.jpg")
              .setFront("assets/skybox/front.jpg")
              .setBack("assets/skybox/back.jpg")
              .build();
    if (!skybox)
    {
        utils::showErrorMessage("unable to create skybox for application");
        return false;
    }
    m_skybox = std::move(skybox.value());

    const std::array<fs::path, 3> modelPaths{"assets/meshes/cube.obj",
                                             "assets/meshes/teapot.obj",
                                             "assets/meshes/bunny.obj"};
    for (const auto& path : modelPaths)
    {
        std::optional<GLModel> model = GLModel::create(path);
        if (!model)
        {
            utils::showErrorMessage("unable to create model from path ", path);
            return false;
        }
        m_models.emplace_back(std::move(model.value()));
    }

    return true;
}

void GLRenderer::initImGuiBackend()
{
#ifdef WINDOW_PLATFORM_WIN32
    ImGui_ImplWin32_InitForOpenGL(m_window.raw());
#elifdef WINDOW_PLATFORM_GLFW
    ImGui_ImplGlfw_InitForOpenGL(m_window.raw(), true);
#endif

    const char* glslVersion = utils::RenderingAPIToGLSLDirective(
#ifndef __EMSCRIPTEN__
        m_glVersionAPI
#endif
    );
    ImGui_ImplOpenGL3_Init(glslVersion);
}

void GLRenderer::cleanup()
{
    m_shaders.clear();
    m_skybox.cleanup();
    m_models.clear();
}

void GLRenderer::draw(const Scene& scene)
{
    // Viewport setup
    //
    // Always query framebuffer size even if the window is not resizable.
    // You'll never know how framebuffer size might differ from window size,
    // especially on high-DPI displays. Not doing so can lead to display
    // bugs like clipping top part of the view.
    const auto [width, height] = m_window.frameBufferSize();
    if (width <= 0 || height <= 0)
    {
        // If frame buffer size is currently (0,0), that means window is
        // minimized (on Windows). Skip drawing.
        // Alternative method is checking on Win32 API side if window was
        // minimized:
        // https://github.com/ocornut/imgui/blob/13c4084362b35ce58a25be70b9f1710dfe3377e9/examples/example_win32_opengl3/main.cpp#L228
        return;
    }

    glViewport(0, 0, width, height);
    m_projection = glm::perspectiveRH(glm::radians(m_drawProps.fieldOfView),
                                      ASPECT_RATIO,
                                      NEAR_CLIP_DISTANCE_Z,
                                      FAR_CLIP_DISTANCE_Z);
    m_view = m_camera.calculateViewMatrix();

    drawScene(scene);

    // Draw render texture into default framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    setColorSpace(ColorSpace::sRGB);
    m_sceneBuffer.draw();

    drawGUI();

    if (Globals::takingScreenshot)
    {
        screenshot();
        Globals::takingScreenshot = false;
    }

    // Buffer swapping behavior is different between OpenGL and Direct3D.
    // While Direct3D manages its own API-specific Swap Chain, buffer
    // swapping in this OpenGL code architecture is delegated to the
    // Win32/GLFW window.
    m_window.swapBuffers();
}

void GLRenderer::drawScene(const Scene& scene)
{
    m_sceneBuffer.use();
    glClearColor(m_drawProps.backgroundColor[0],
                 m_drawProps.backgroundColor[1],
                 m_drawProps.backgroundColor[2],
                 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    setColorSpace(ColorSpace::Linear);

    drawModels(scene);
    if (m_drawProps.skyboxEnabled)
    {
        m_skybox.draw(m_projection, m_view);
    }
}

void GLRenderer::drawModels(const Scene& scene)
{
    if (scene.children().empty())
    {
        return;
    }

    GLShader& shader
        = m_shaders[static_cast<size_t>(m_drawProps.lightingModel)];
    shader.use();

    // Setup uniform values shared by all scene nodes, avoiding doing
    // unnecessary work during iteration
    shader.setUniform("u_light.direction", m_drawProps.lightDirection);
    shader.setUniform("u_viewPos", m_camera.position());

#ifndef __EMSCRIPTEN__
    // glPolygonMode is not supported in OpenGL ES 3.0
    glPolygonMode(GL_FRONT_AND_BACK,
                  m_drawProps.wireframeModeEnabled ? GL_LINE : GL_FILL);
#endif

    // TODO: Introduce instanced rendering
    size_t cachedModelID = std::numeric_limits<size_t>::max();
    const GLModel* model = nullptr;
    for (const SceneNode& sceneNode : scene.children())
    {
        // Only bind vertex array if model changes
        if (static_cast<size_t>(sceneNode.model) != cachedModelID)
        {
            model = &m_models[static_cast<size_t>(sceneNode.model)];
            glBindVertexArray(model->vertexArray());
        }
        else
        {
            continue;
        }

        // Model transform
        // Translate
        glm::mat4 modelMatrix
            = glm::translate(glm::mat4(1.0f), sceneNode.position);

        // Avoid Gimbal-lock by converting Euler angles to quaternions
        const glm::quat quatX
            = glm::angleAxis(glm::radians(sceneNode.rotation.x),
                             glm::vec3(1.0f, 0.0f, 0.0f));
        const glm::quat quatY
            = glm::angleAxis(glm::radians(sceneNode.rotation.y),
                             glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::quat quatZ
            = glm::angleAxis(glm::radians(sceneNode.rotation.z),
                             glm::vec3(0.0f, 0.0f, 1.0f));
        const glm::quat quat = quatZ * quatY * quatX;
        modelMatrix *= glm::mat4_cast(quat);

        // Concat matrix transformations on CPU to avoid unnecessary
        // multiplications in GLSL. Results would be the same for all
        // vertices.
        const glm::mat4 mvp = m_projection * m_view * modelMatrix;
        const glm::mat3 normalMatrix
            = glm::mat3(glm::transpose(glm::inverse(modelMatrix)));

        // Scene node-specific uniforms
        shader.setUniform("u_model", modelMatrix);
        shader.setUniform("u_mvp", mvp);
        shader.setUniform("u_normalMatrix", normalMatrix);
        shader.setUniform("u_material.color", sceneNode.color);
        shader.setUniform("u_material.specularReflectivity",
                          sceneNode.specularReflectivity);
        shader.setUniform("u_material.shininess", sceneNode.shininess);

        glDrawElements(GL_TRIANGLES,
                       static_cast<GLsizei>(model->indices().size()),
                       GL_UNSIGNED_INT,
                       nullptr);
    }

    // Reset state
#ifndef __EMSCRIPTEN__
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
#endif
}

void GLRenderer::drawGUI()
{
    // ImGui is already sRGB, just lay it over current framebuffer
    setColorSpace(ColorSpace::Linear);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void GLRenderer::screenshot()
{
#ifndef __EMSCRIPTEN__
    glReadBuffer(GL_BACK);  // Set backbuffer as read target
    // Disable padding on GPU->CPU copy
    glPixelStorei(GL_PACK_ALIGNMENT, 1);

    const auto [width, height] = m_window.frameBufferSize();
    constexpr auto rgbChannelCount = 3;
    std::vector<GLubyte> frameBufferData(
        static_cast<size_t>(width * height * rgbChannelCount));
    glReadPixels(0,
                 0,
                 width,
                 height,
                 GL_RGB,
                 GL_UNSIGNED_BYTE,
                 frameBufferData.data());

    // TODO: PNG output is not optimal, it is 20-50% larger than a file
    // written by a decent optimizing implementation
    constexpr const char* screenshotFilename = "screenshot.png";
    // OpenGL's origin is bottom-left, PNG is top-left
    stbi_flip_vertically_on_write(true);
    const int fileWriteSuccess = stbi_write_png(screenshotFilename,
                                                width,
                                                height,
                                                rgbChannelCount,
                                                frameBufferData.data(),
                                                width * rgbChannelCount);
    if (fileWriteSuccess == 0)
    {
        utils::showErrorMessage("unable to write screenshot into file",
                                screenshotFilename);
    }
#endif
}

void GLRenderer::setVSyncEnabled(const bool vsyncEnabled)
{
    m_window.setVSyncEnabled(vsyncEnabled);
}

void GLRenderer::setColorSpace(const ColorSpace colorSpace)
{
#ifndef __EMSCRIPTEN__
    if (colorSpace == ColorSpace::sRGB)
    {
        glEnable(GL_FRAMEBUFFER_SRGB);
    }
    else
    {
        glDisable(GL_FRAMEBUFFER_SRGB);
    }
#endif
    // For OpenGL ES, gamma correction will be handled by framebuffer shader
    // instead
}
