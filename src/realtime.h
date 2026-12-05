#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>

#include <unordered_map>
#include <QElapsedTimer>
#include <QOpenGLWidget>
#include <QTime>
#include <QTimer>
#include "utils/sceneparser.h"
#include <map>
#include <memory>
#include "gl/meshbuffer.h"
#include "shapes/shape.h"
#include "camera/camera.h"
#include "gl/shaderprogram.h"
#include "gl/shadowmap.h"
#include "gl/fbo.h"
#include "gl/texture.h"


class Realtime : public QOpenGLWidget
{
public:
    Realtime(QWidget *parent = nullptr);
    void finish();                                      // Called on program exit
    void sceneChanged();
    void settingsChanged();
    void saveViewportImage(std::string filePath);

public slots:
    void tick(QTimerEvent* event);                      // Called once per tick of m_timer

protected:
    void initializeGL() override;                       // Called once at the start of the program
    void paintGL() override;                            // Called whenever the OpenGL context changes or by an update() request
    void resizeGL(int width, int height) override;      // Called when window size changes

private:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void timerEvent(QTimerEvent *event) override;
    void updateMeshes(bool force = false);
    void renderShadowPass();
    void renderScene();
    void rebuildRenderLists();
    void setMaterialUniforms(const SceneMaterial &m, GLuint texId);

    // Tick Related Variables
    int m_timer;                                        // Stores timer which attempts to run ~60 times per second
    QElapsedTimer m_elapsedTimer;                       // Stores timer which keeps track of actual time between frames

    // Input Related Variables
    bool m_mouseDown = false;                           // Stores state of left mouse button
    glm::vec2 m_prev_mouse_pos;                         // Stores mouse position
    std::unordered_map<Qt::Key, bool> m_keyMap;         // Stores whether keys are pressed or not

    // Device Correction Variables
    double m_devicePixelRatio;
    RenderData m_renderData;
    ShaderProgram m_shader;
    bool m_glReady = false;

    struct PrimitiveMesh {
        std::unique_ptr<Shape> shape;
        MeshBuffer buffer;
    };
    std::map<PrimitiveType, PrimitiveMesh> m_meshes;
    int m_currParam1 = -1;
    int m_currParam2 = -1;

    struct RenderObject {
        PrimitiveType type;
        glm::mat4 model;
        glm::mat3 normalMatrix;
        SceneMaterial material;
        GLuint texId = 0;
    };
    std::vector<RenderObject> m_objects;
    Camera m_camera;

    // shadows
    ShadowMap     m_shadowMap;
    ShaderProgram m_shadowShader;
    int           m_shadowLightIndex = -1;  // which light is the moon, -1 if none
    glm::vec3     m_sceneCenter{0.f};
    float         m_sceneRadius = 1.f;
    static constexpr int SHADOW_TEX_UNIT = 5;

    std::unordered_map<std::string, GLuint> m_textures;   // filename -> GL texture id
    void loadSceneTextures();
    void deleteTextures();

    // FBO (Lab 11)
    FBO m_fbo;                          // canvas the scene is drawn into
    FullscreenQuad m_fullscreenQuad;    // shows the canvas on screen
    ShaderProgram m_textureShader;      // texture.vert / texture.frag
    int m_fboWidth = 0, m_fboHeight = 0;     // size in real pixels

    void makeFBO();
    // draw two textures onto the quad
    void paintTexture(GLuint sceneTex, GLuint bloomTex);

    // Bloom
    FBO m_pingpong[2];                 //GUIDE pingpongFBO[2]
    ShaderProgram m_blurShader;
    GLuint blurBrightParts();          // return blurred texture

    // Instancing
    //shapes with the same type + material, drawn together
    struct InstanceBatch {
        PrimitiveType type;
        SceneMaterial material;
        GLuint texId = 0;
        bool castsShadow = true;
        std::vector<glm::mat4> models;
    };
    static constexpr int MAX_INSTANCES = 250;   //my macbook limit
    std::vector<InstanceBatch> m_batches;
    void buildBatches();
    void renderBatches(const ShaderProgram &shader, bool shadowPass);

    // generated lanterns (hard-coded for final)
    int m_sceneShapeCount = 0;
    int m_lastLanternCount = 0;
    void addGeneratedLanterns();
    // Random wishes
    void assignRandomWishes();

    // Timing for instance
    double m_timeSum = 0.0;
    int m_timeFrames = 0;
    void timedRenderScene();
};
