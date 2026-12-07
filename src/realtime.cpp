#include "realtime.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include "settings.h"
#include "shapes/cube.h"
#include "shapes/sphere.h"
#include "shapes/cone.h"
#include "shapes/cylinder.h"
#include <algorithm>

static int lightTypeToInt(LightType type) {
    switch (type) {
    case LightType::LIGHT_DIRECTIONAL: return 0;
    case LightType::LIGHT_POINT: return 1;
    case LightType::LIGHT_SPOT: return 2;
    }
    return 0;
}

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
    m_meshes[PrimitiveType::PRIMITIVE_CUBE].shape = std::make_unique<Cube>();
    m_meshes[PrimitiveType::PRIMITIVE_SPHERE].shape = std::make_unique<Sphere>();
    m_meshes[PrimitiveType::PRIMITIVE_CONE].shape = std::make_unique<Cone>();
    m_meshes[PrimitiveType::PRIMITIVE_CYLINDER].shape = std::make_unique<Cylinder>();
}

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // Students: anything requiring OpenGL calls when the program exits should be done here
    for (auto &[type, mesh] : m_meshes) {
        mesh.buffer.destroy();
    }
    m_shader.destroy();
    m_shadowShader.destroy();
    m_shadowMap.cleanup();
    deleteTextures();
    m_fbo.destroy();
    m_pingpong[0].destroy();
    m_pingpong[1].destroy();
    m_fullscreenQuad.destroy();
    m_textureShader.destroy();
    m_blurShader.destroy();
    m_fogFbo.destroy();
    m_dofFbo.destroy();
    m_fogShader.destroy();
    m_dofShader.destroy();
    cleanupWater();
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
    glClearColor(0.f,0.f,0.f,1.f);
    m_shader.load(":/resources/shaders/default.vert", ":/resources/shaders/default.frag");
    m_shadowShader.load(":/resources/shaders/shadow.vert", ":/resources/shaders/shadow.frag");
    m_shadowMap.init(settings.shadowMapSize);
    for (auto &[type, mesh] : m_meshes) {
        mesh.buffer.create();
    }
    m_glReady = true;
    updateMeshes(true);

    m_textureShader.load(":/resources/shaders/texture.vert", ":/resources/shaders/texture.frag");
    m_blurShader.load(":/resources/shaders/texture.vert", ":/resources/shaders/blur.frag");
    m_fogShader.load(":/resources/shaders/texture.vert", ":/resources/shaders/fog.frag");
    m_dofShader.load(":/resources/shaders/texture.vert", ":/resources/shaders/dof.frag");
    m_fullscreenQuad.init();
    makeFBO();
    initializeWater();
    updateWaterMesh();
}

// pass 1: draw depth from the moon into the shadow map
void Realtime::renderShadowPass() {
    if (!settings.shadowsEnabled || m_shadowLightIndex < 0) return;

    glm::vec3 moonDir = glm::vec3(m_renderData.lights[m_shadowLightIndex].dir);
    m_shadowMap.updateLightMatrix(moonDir, m_sceneCenter, m_sceneRadius);

    m_shadowMap.beginDepthPass();
    m_shadowShader.bind();
    m_shadowShader.setMat4("u_lightSpaceMatrix", m_shadowMap.lightSpaceMatrix());

    m_shadowShader.setInt("useInstancing", false);
    if (settings.instancing) {
        renderBatches(m_shadowShader, true);
    } else {
        for (const RenderObject &obj : m_objects) {
            auto it = m_meshes.find(obj.type);
            if (it == m_meshes.end()) continue;
            // glow-only objects (like the moon sphere) shouldn't block the moon
            if (glm::vec3(obj.material.cDiffuse) == glm::vec3(0.f)) continue;

            m_shadowShader.setMat4("u_model", obj.model);
            it->second.buffer.draw();
        }
    }

    m_shadowShader.unbind();
    m_shadowMap.endDepthPass();
}

//draw 3d scenes
void Realtime::renderScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_shader.bind();
    m_shader.setMat4("viewMatrix", m_camera.getViewMatrix());
    m_shader.setMat4("projMatrix", m_camera.getProjectionMatrix());
    m_shader.setVec3("camPos", m_camera.getPosition());
    m_shader.setFloat("ka", m_renderData.globalData.ka);
    m_shader.setFloat("kd", m_renderData.globalData.kd);
    m_shader.setFloat("ks", m_renderData.globalData.ks);

    int numLights = std::min(int(m_renderData.lights.size()), 8);
    m_shader.setInt("numLights", numLights);
    for (int i = 0; i < numLights; i++) {
        const SceneLightData &light = m_renderData.lights[i];
        std::string prefix = "lights[" + std::to_string(i) + "].";
        m_shader.setInt(prefix + "type", lightTypeToInt(light.type));
        m_shader.setVec3(prefix + "color", glm::vec3(light.color));
        m_shader.setVec3(prefix + "pos", glm::vec3(light.pos));
        m_shader.setVec3(prefix + "dir", glm::vec3(light.dir));
        m_shader.setVec3(prefix + "function", light.function);
        m_shader.setFloat(prefix + "angle", light.angle);
        m_shader.setFloat(prefix + "penumbra", light.penumbra);
    }

    // hand the shadow map to default.frag
    m_shadowMap.bindTexture(SHADOW_TEX_UNIT);
    m_shader.setInt("u_shadowMap", SHADOW_TEX_UNIT);
    m_shader.setMat4("u_lightSpaceMatrix", m_shadowMap.lightSpaceMatrix());
    m_shader.setInt("u_shadowsEnabled", settings.shadowsEnabled && m_shadowLightIndex >= 0);
    m_shader.setInt("u_shadowLightIndex", m_shadowLightIndex);
    m_shader.setFloat("u_shadowBias", settings.shadowBias);
    m_shader.setInt("u_pcfRadius", settings.pcfRadius);

    //turns the softness into spacing in the shadow map so the soft edge looks the same
    float pcfStep = settings.shadowSoftness / (2.f * m_sceneRadius)
                    / std::max(settings.pcfRadius, 1);
    m_shader.setFloat("u_pcfStep", pcfStep);

    m_shader.setInt("useInstancing", false);
    if (settings.instancing) {
        renderBatches(m_shader, false);                         // instancing ON: few draw calls
    } else {
        for (const RenderObject &obj : m_objects) {
            auto it = m_meshes.find(obj.type);
            if (it == m_meshes.end()) {
                continue;
            }
            m_shader.setMat4("modelMatrix", obj.model);
            m_shader.setMat3("normalMatrix", obj.normalMatrix);
            setMaterialUniforms(obj.material, obj.texId);
            it->second.buffer.draw();
        }
    }

    m_shader.unbind();
    renderWater();
}

void Realtime::setMaterialUniforms(const SceneMaterial &m, GLuint texId) {
    m_shader.setVec3("cAmbient", glm::vec3(m.cAmbient));
    m_shader.setVec3("cDiffuse", glm::vec3(m.cDiffuse));
    m_shader.setVec3("cSpecular", glm::vec3(m.cSpecular));
    m_shader.setFloat("shininess", m.shininess);

    bool useTex = (texId != 0);
    m_shader.setInt("useTexture", useTex);
    if (useTex) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texId);
        m_shader.setInt("tex", 0);
        m_shader.setVec2("repeatUV", glm::vec2(m.textureMap.repeatU, m.textureMap.repeatV));
        m_shader.setFloat("blend", m.blend);
    }
}

void Realtime::paintGL() {
    // Students: anything requiring OpenGL calls every frame should be done here
    GLint screenFBO;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &screenFBO);

    renderShadowPass();

    //draw the scene into canvas
    m_fbo.bind();
    timedRenderScene();
    glDisable(GL_DEPTH_TEST);           // fullscreen passes below don't need depth testing

    auto bindScreen = [&] {
        glBindFramebuffer(GL_FRAMEBUFFER, screenFBO);
        glViewport(0, 0, m_fboWidth, m_fboHeight);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    };

    // Ke: depth buffer view goes straight to the screen (no tone mapping)
    if (settings.showDepth) {
        bindScreen();
        applyFog(m_fbo.texture(0), m_fbo.texture(1));
        glEnable(GL_DEPTH_TEST);
        return;
    }

    GLuint sceneTex  = m_fbo.texture(0);
    GLuint brightTex = m_fbo.texture(1);

    // Ke: fog on the HDR scene + its bright parts
    if (settings.fogEnabled) {
        m_fogFbo.bind();
        applyFog(sceneTex, brightTex);
        sceneTex  = m_fogFbo.texture(0);
        brightTex = m_fogFbo.texture(1);
    }

    //bloom blur the bright parts (texture 1)
    GLuint bloomTex = blurBrightParts(brightTex);

    // Ke: depth of field on scene + bloom, still HDR
    if (settings.dofEnabled || settings.showCoC) {
        GLuint dofBloom = settings.bloom ? bloomTex : 0;
        if (settings.showCoC) {             // debug view: straight to the screen
            bindScreen();
            applyDof(sceneTex, dofBloom);
            glEnable(GL_DEPTH_TEST);
            return;
        }
        m_dofFbo.bind();
        applyDof(sceneTex, dofBloom);
        sceneTex = m_dofFbo.texture(0);
        bloomTex = 0;                       // already added inside the DoF pass
    }

    //draw the canvas onto the screen
    bindScreen();
    paintTexture(sceneTex, bloomTex);   // scene + bloom
    glEnable(GL_DEPTH_TEST);
}

void Realtime::resizeGL(int w, int h) {
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here
    m_camera.setAspectRatio(float(w) / float(h));
    makeFBO();                          //resize canvas
}

void Realtime::sceneChanged() {
    if (!SceneParser::parse(settings.sceneFilePath, m_renderData)) {
        std::cerr << "Failed to parse " << settings.sceneFilePath << std::endl;
        return;
    }
    std::cout << "Parsed scene: " << m_renderData.shapes.size() << " shapes, " << m_renderData.lights.size() << " lights" << std::endl;
    float aspect = float(size().width()) / float(size().height());
    m_camera.init(m_renderData.cameraData, aspect, settings.nearPlane, settings.farPlane);
    // Ke: a new scene resets the camera, so stop any path playback
    m_pathPlaying = false;
    m_onPath = false;
    notifyPathChanged();

    makeCurrent();
    deleteTextures();
    m_sceneShapeCount = int(m_renderData.shapes.size());   // json shapes only
    addGeneratedLanterns();                                 // + hard-coded lanterns
    assignRandomWishes();
    loadSceneTextures();
    rebuildRenderLists();
    m_hasWater = m_renderData.waterData.enabled;
    updateWaterMesh();

    // the moon = first directional light (same 8-light cap as paintGL)
    m_shadowLightIndex = -1;
    int numLights = std::min(int(m_renderData.lights.size()), 8);
    for (int i = 0; i < numLights; i++) {
        if (m_renderData.lights[i].type == LightType::LIGHT_DIRECTIONAL) {
            m_shadowLightIndex = i;
            break;
        }
    }

    // fit the moon's view around the whole scene
    std::vector<glm::mat4> models;
    for (int i = 0; i < m_sceneShapeCount; i++) models.push_back(m_objects[i].model);
    ShadowMap::boundsFromModelMatrices(models, m_sceneCenter, m_sceneRadius);
    doneCurrent();
    update(); // asks for a PaintGL() call to occur
}

void Realtime::settingsChanged() {
    m_camera.setPlanes(settings.nearPlane, settings.farPlane);
    m_path.setClosed(settings.pathLoop);                // Ke: camera path
    if (m_onPath && !m_pathPlaying) applyPathPose();    // e.g. toggling loop/constant speed while paused
    if (m_glReady) {
        makeCurrent();
        updateMeshes();
        if (settings.shadowMapSize != m_shadowMap.size()) {
            m_shadowMap.resize(settings.shadowMapSize);
        }
        // lantern slider moved -> regenerate + regroup
        if (!settings.sceneFilePath.empty() && settings.lanternCount != m_lastLanternCount) {
            addGeneratedLanterns();
            assignRandomWishes();
            loadSceneTextures();
            rebuildRenderLists();
        }
        doneCurrent();
    }
    update(); // asks for a PaintGL() call to occur
}

void Realtime::updateMeshes(bool force) {
    if (!force && settings.shapeParameter1 == m_currParam1 && settings.shapeParameter2 == m_currParam2) {
        return;
    }
    m_currParam1 = settings.shapeParameter1;
    m_currParam2 = settings.shapeParameter2;
    for (auto &[type, mesh] : m_meshes) {
        mesh.shape->updateParams(m_currParam1, m_currParam2);
        mesh.buffer.upload(mesh.shape->generateShape());
    }
}

void Realtime::rebuildRenderLists() {
    m_objects.clear();
    for (const RenderShapeData &shape : m_renderData.shapes) {
        RenderObject obj;
        obj.type = shape.primitive.type;
        obj.model = shape.ctm;
        obj.normalMatrix = glm::transpose(glm::inverse(glm::mat3(shape.ctm)));
        obj.material = shape.primitive.material;
        if (obj.material.textureMap.isUsed) {
            auto it = m_textures.find(obj.material.textureMap.filename);
            if (it != m_textures.end()) obj.texId = it->second;
        }
        m_objects.push_back(obj);
    }
    buildBatches();
}

void Realtime::loadSceneTextures() {
    for (const RenderShapeData &s : m_renderData.shapes) {
        const SceneFileMap &tm = s.primitive.material.textureMap;
        if (tm.isUsed && !m_textures.count(tm.filename)) {
            m_textures[tm.filename] = loadTexture(tm.filename);
        }
    }
}

void Realtime::deleteTextures() {
    for (auto &[path, id] : m_textures) if (id) glDeleteTextures(1, &id);
    m_textures.clear();
}

// ================== Camera Movement!

void Realtime::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;

    // Ke: camera path shortcuts (K = record keyframe, P = play/pause)
    if (!event->isAutoRepeat()) {
        if (event->key() == Qt::Key_K) addPathKeyframe();
        if (event->key() == Qt::Key_P) togglePathPlayback();
    }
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

        if (m_pathPlaying) return;   // Ke: the path owns the camera while playing
        m_onPath = false;

        // Use deltaX and deltaY here to rotate
        float sensitivity = 0.005f;
        m_camera.rotate(glm::vec3(0.f, 1.f, 0.f), -deltaX * sensitivity);
        glm::vec3 right = glm::cross(m_camera.getLook(), m_camera.getUp());
        m_camera.rotate(right, -deltaY * sensitivity);

        update(); // asks for a PaintGL() call to occur
    }
}

void Realtime::timerEvent(QTimerEvent *event) {
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();

    // Use deltaTime and m_keyMap here to move around
    glm::vec3 look = glm::normalize(m_camera.getLook());
    glm::vec3 right = glm::normalize(glm::cross(look, m_camera.getUp()));

    glm::vec3 direction(0.f);
    if (m_keyMap[Qt::Key_W]) direction += look;
    if (m_keyMap[Qt::Key_S]) direction -= look;
    if (m_keyMap[Qt::Key_D]) direction += right;
    if (m_keyMap[Qt::Key_A]) direction -= right;
    if (m_keyMap[Qt::Key_Space]) direction += glm::vec3(0.f, 1.f, 0.f);
    if (m_keyMap[Qt::Key_Control]) direction -= glm::vec3(0.f, 1.f, 0.f);

    // Ke: while a camera path is playing it owns the camera; manual movement is ignored
    bool pathMoved = updateCameraPath(deltaTime);
    if (!pathMoved && glm::length(direction) > 0.f) {
        m_camera.translate(5.f * deltaTime * glm::normalize(direction));
        m_onPath = false;
    }

    updateWaterAnimation(deltaTime);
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
