#include "realtime.h"
#include "utils/sceneparser.h"
#include "utils/shaderloader.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include "settings.h"
#include <algorithm>
#include <string>
using namespace Parsing;
// ================== Rendering the Scene!

Realtime::Realtime(QWidget *parent)
    : QOpenGLWidget(parent)
{
    m_prev_mouse_pos = glm::vec2(size().width()/2, size().height()/2);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_keyMap[Qt::Key_W]       = false;
    m_keyMap[Qt::Key_A]       = false;
    m_keyMap[Qt::Key_S]       = false;
    m_keyMap[Qt::Key_D]       = false;
    m_keyMap[Qt::Key_Control] = false;
    m_keyMap[Qt::Key_Space]   = false;

    // If you must use this function, do not edit anything above this
}

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();
    for (auto &[type, sm] : m_meshes) sm.mesh.destroy();
    glDeleteProgram(m_shader);
    deleteTextures();
    m_fbo.destroy();
    m_fullscreen_quad.destroy();
    glDeleteProgram(m_texture_shader);
    m_pingpong[0].destroy();
    m_pingpong[1].destroy();
    glDeleteProgram(m_blur_shader);
    this->doneCurrent();

}

void Realtime::initializeGL() {
    m_devicePixelRatio = this->devicePixelRatio();

    m_timer = startTimer(1000/60);
    m_elapsedTimer.start();

    // Initializing GL.
    // GLEW (GL Extension Wrangler) provides access to OpenGL functions.
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Error while initializing GL: " << glewGetErrorString(err) << std::endl;
    }
    std::cout << "Initialized GL: Version " << glewGetString(GLEW_VERSION) << std::endl;

    // Allows OpenGL to draw objects appropriately on top of one another
    glEnable(GL_DEPTH_TEST);
    // Tells OpenGL to only draw the front face
    glEnable(GL_CULL_FACE);
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here

    glClearColor(0.f, 0.f, 0.f, 1.f);
    m_shader = ShaderLoader::createShaderProgram(":/resources/shaders/default.vert",
                                                 ":/resources/shaders/default.frag");

    m_meshes[PrimitiveType::PRIMITIVE_CUBE].shape     = std::make_unique<Cube>();
    m_meshes[PrimitiveType::PRIMITIVE_SPHERE].shape   = std::make_unique<Sphere>();
    m_meshes[PrimitiveType::PRIMITIVE_CONE].shape     = std::make_unique<Cone>();
    m_meshes[PrimitiveType::PRIMITIVE_CYLINDER].shape = std::make_unique<Cylinder>();
    for (auto &[type, sm] : m_meshes) sm.mesh.init();

    m_glReady = true;
    rebuildMeshes();

    m_texture_shader = ShaderLoader::createShaderProgram(":/resources/shaders/texture.vert",
                                                         ":/resources/shaders/texture.frag");
    m_fullscreen_quad.init();
    makeFBO();

    m_blur_shader = ShaderLoader::createShaderProgram(":/resources/shaders/texture.vert",
                                                      ":/resources/shaders/blur.frag");

}
void Realtime::rebuildMeshes() {
    m_p1 = settings.shapeParameter1;
    m_p2 = settings.shapeParameter2;
    for (auto &[type, sm] : m_meshes) {
        sm.shape->updateParams(m_p1, m_p2);
        sm.mesh.upload(sm.shape->getVertexData());
    }
}

void Realtime::deleteTextures() {
    for (auto &[path, id] : m_textures) if (id) glDeleteTextures(1, &id);
    m_textures.clear();
}

//draw 3d scenes
void Realtime::renderScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(m_shader);
    glUniform1i(loc("useInstancing"), false);
    setFrameUniforms();
    if (settings.instancing) {
        renderBatches();                                        // instancing ON: few draw calls
    } else {
        for (const RenderShapeData &s : m_renderData.shapes) {
            auto it = m_meshes.find(s.primitive.type);
            if (it == m_meshes.end()) continue;
            setShapeUniforms(s);
            it->second.mesh.draw();
        }
    }
    glUseProgram(0);
}


void Realtime::paintGL() {
    GLint screenFBO;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &screenFBO);

    //draw the scene into canvas
    m_fbo.bind();
    //renderScene();
    timedRenderScene();
    //bloom blur the bright parts (texture 1)
    GLuint bloomTex = blurBrightParts();

    //draw the canvas onto the screen
    glBindFramebuffer(GL_FRAMEBUFFER, screenFBO);
    glViewport(0, 0, m_fbo_width, m_fbo_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    //paintTexture(m_fbo.texture());
    //paintTexture(bloomTex);
    paintTexture(m_fbo.texture(), bloomTex);   // scene + bloom
}

GLint Realtime::loc(const std::string &name) const {
    return glGetUniformLocation(m_shader, name.c_str());
}

void Realtime::setFrameUniforms() {
    glm::mat4 view = m_camera.getView();
    glm::mat4 proj = m_camera.getProj();
    glm::vec3 camPos = m_camera.getPos();
    glUniformMatrix4fv(loc("viewMatrix"), 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(loc("projMatrix"), 1, GL_FALSE, &proj[0][0]);
    glUniform3fv(loc("camPos"), 1, &camPos[0]);

    const SceneGlobalData &g = m_renderData.globalData;
    glUniform1f(loc("ka"), g.ka);
    glUniform1f(loc("kd"), g.kd);
    glUniform1f(loc("ks"), g.ks);

    int n = std::min((int)m_renderData.lights.size(), 8);
    glUniform1i(loc("numLights"), n);
    for (int i = 0; i < n; i++) {
        const SceneLightData &l = m_renderData.lights[i];
        std::string b = "lights[" + std::to_string(i) + "].";
        glUniform1i(loc(b + "type"), (int)l.type);
        glUniform3f(loc(b + "color"), l.color.r, l.color.g, l.color.b);
        glUniform3f(loc(b + "pos"),   l.pos.x, l.pos.y, l.pos.z);
        glUniform3f(loc(b + "dir"),   l.dir.x, l.dir.y, l.dir.z);
        glUniform3fv(loc(b + "atten"), 1, &l.function[0]);
        glUniform1f(loc(b + "angle"), l.angle);
        glUniform1f(loc(b + "penumbra"), l.penumbra);
    }
}

void Realtime::setMaterialUniforms(const SceneMaterial &m, GLuint texId) {
    glUniform3f(loc("cAmbient"),  m.cAmbient.r,  m.cAmbient.g,  m.cAmbient.b);
    glUniform3f(loc("cDiffuse"),  m.cDiffuse.r,  m.cDiffuse.g,  m.cDiffuse.b);
    glUniform3f(loc("cSpecular"), m.cSpecular.r, m.cSpecular.g, m.cSpecular.b);
    glUniform1f(loc("shininess"), m.shininess);

    bool useTex = (texId != 0);
    glUniform1i(loc("useTexture"), useTex);
    if (useTex) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texId);
        glUniform1i(loc("tex"), 0);
        glUniform2f(loc("repeatUV"), m.textureMap.repeatU, m.textureMap.repeatV);
        glUniform1f(loc("blend"), m.blend);
    }
}

void Realtime::setShapeUniforms(const RenderShapeData &s) {
    glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(s.ctm)));
    glUniformMatrix4fv(loc("modelMatrix"), 1, GL_FALSE, &s.ctm[0][0]);
    glUniformMatrix3fv(loc("normalMatrix"), 1, GL_FALSE, &normalMat[0][0]);

    GLuint texId = 0;
    const SceneMaterial &m = s.primitive.material;
    if (m.textureMap.isUsed) {
        auto it = m_textures.find(m.textureMap.filename);
        if (it != m_textures.end()) texId = it->second;
    }
    setMaterialUniforms(m, texId);
}


void Realtime::resizeGL(int w, int h) {
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);
    m_camera.setAspect((float)w / (float)h);
    // Students: anything requiring OpenGL calls when the program starts should be done here
    makeFBO();                          //resize canvas
}

void Realtime::sceneChanged() {
    m_renderData = Parsing::RenderData();   // clear the old scene
    if (!Parsing::SceneParser::parse(settings.sceneFilePath, m_renderData)) {
        std::cerr << "Failed to parse " << settings.sceneFilePath << std::endl;
        return;
    }
    std::cout << "Loaded " << m_renderData.shapes.size() << " shapes, "
              << m_renderData.lights.size() << " lights" << std::endl;
    float aspect = (float)width() / (float)height();
    m_camera.init(m_renderData.cameraData, aspect, settings.nearPlane, settings.farPlane);

    makeCurrent();
    deleteTextures();
    for (const RenderShapeData &s : m_renderData.shapes) {
        const SceneFileMap &tm = s.primitive.material.textureMap;
        if (tm.isUsed && !m_textures.count(tm.filename)) {
            m_textures[tm.filename] = loadTexture(tm.filename);
        }
    }

    m_sceneShapeCount = m_renderData.shapes.size();   // json shapes only
    addGeneratedLanterns();                            // + hard-coded lanterns
    buildBatches();                                    // instancing                                          // instancing: group shapes (after textures)

    update(); // asks for a PaintGL() call to occur
}

void Realtime::settingsChanged() {
    m_camera.setPlanes(settings.nearPlane, settings.farPlane);

    // only re-tessellate when the shape params actually change
    if (m_glReady && (settings.shapeParameter1 != m_p1 || settings.shapeParameter2 != m_p2)) {
        makeCurrent();
        rebuildMeshes();
    }
    // lantern slider moved -> regenerate + regroup
    if (m_glReady && !settings.sceneFilePath.empty() && settings.lanternCount != m_lastLanternCount) {
        makeCurrent();
        addGeneratedLanterns();
        buildBatches();
    }
    update(); // asks for a PaintGL() call to occur
}

// ================== Camera Movement!

void Realtime::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;
}

void Realtime::keyReleaseEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = false;
}

void Realtime::mousePressEvent(QMouseEvent *event) {
    if (event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = true;
        m_prev_mouse_pos = glm::vec2(event->position().x(), event->position().y());
    }
}

void Realtime::mouseReleaseEvent(QMouseEvent *event) {
    if (!event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = false;
    }
}

void Realtime::mouseMoveEvent(QMouseEvent *event) {
    if (m_mouseDown) {
        int posX = event->position().x();
        int posY = event->position().y();
        int deltaX = posX - m_prev_mouse_pos.x;
        int deltaY = posY - m_prev_mouse_pos.y;
        m_prev_mouse_pos = glm::vec2(posX, posY);

        // Use deltaX and deltaY here to rotate
        const float sensitivity = 0.005f;   // radians per pixel
        // left/right: spin around world up (0,1,0)
        m_camera.rotate(glm::vec3(0.f, 1.f, 0.f), -deltaX * sensitivity);
        // up/down: tilt around the camera's right vector
        m_camera.rotate(m_camera.getRight(), -deltaY * sensitivity);

        update(); // asks for a PaintGL() call to occur
    }
}

void Realtime::timerEvent(QTimerEvent *event) {
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();

    // Use deltaTime and m_keyMap here to move around
    glm::vec3 look  = m_camera.getLook();
    glm::vec3 right = m_camera.getRight();       // perpendicular to look and up
    glm::vec3 worldUp(0.f, 1.f, 0.f);

    glm::vec3 dir(0.f);
    if (m_keyMap[Qt::Key_W])       dir += look;
    if (m_keyMap[Qt::Key_S])       dir -= look;
    if (m_keyMap[Qt::Key_D])       dir += right;
    if (m_keyMap[Qt::Key_A])       dir -= right;
    if (m_keyMap[Qt::Key_Space])   dir += worldUp;
    if (m_keyMap[Qt::Key_Control]) dir -= worldUp;

    if (dir != glm::vec3(0.f)) {
        m_camera.translate(dir * 5.f * deltaTime);   // 5 world units per second
    }

    update(); // asks for a PaintGL() call to occur
}

// DO NOT EDIT
void Realtime::saveViewportImage(std::string filePath) {
    // Make sure we have the right context and everything has been drawn
    makeCurrent();

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int fixedWidth = viewport[2];
    int fixedHeight = viewport[3];

    // Create Frame Buffer
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // Create a color attachment texture
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fixedWidth, fixedHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    // Optional: Create a depth buffer if your rendering uses depth testing
    GLuint rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, fixedWidth, fixedHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Framebuffer is not complete!" << std::endl;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }

    // Render to the FBO
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, fixedWidth, fixedHeight);

    // Clear and render your scene here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    paintGL();

    // Read pixels from framebuffer
    std::vector<unsigned char> pixels(fixedWidth * fixedHeight * 3);
    glReadPixels(0, 0, fixedWidth, fixedHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // Unbind the framebuffer to return to default rendering to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Convert to QImage
    QImage image(pixels.data(), fixedWidth, fixedHeight, QImage::Format_RGB888);
    QImage flippedImage = image.mirrored(); // Flip the image vertically

    // Save to file using Qt
    QString qFilePath = QString::fromStdString(filePath);
    if (!flippedImage.save(qFilePath)) {
        std::cerr << "Failed to save image to " << filePath << std::endl;
    }

    // Clean up
    glDeleteTextures(1, &texture);
    glDeleteRenderbuffers(1, &rbo);
    glDeleteFramebuffers(1, &fbo);
}