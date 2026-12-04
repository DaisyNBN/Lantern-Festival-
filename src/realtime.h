#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>
#include "utils/sceneparser.h"
#include "camera.h"
#include "shapes.h"
#include "glmesh.h"
#include <memory>
#include "texture.h"
#include <string>
#include "fbo.h"

#include <unordered_map>
#include <QElapsedTimer>
#include <QOpenGLWidget>
#include <QTime>
#include <QTimer>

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

    // Tick Related Variables
    int m_timer;                                        // Stores timer which attempts to run ~60 times per second
    QElapsedTimer m_elapsedTimer;                       // Stores timer which keeps track of actual time between frames

    // Input Related Variables
    bool m_mouseDown = false;                           // Stores state of left mouse button
    glm::vec2 m_prev_mouse_pos;                         // Stores mouse position
    std::unordered_map<Qt::Key, bool> m_keyMap;         // Stores whether keys are pressed or not

    // Device Correction Variables
    double m_devicePixelRatio;

    Parsing::RenderData m_renderData;   // parsed scene (shapes, lights, camera)
    GLuint m_shader = 0;                 // shader program

    Camera m_camera;

    struct ShapeMesh {
        std::unique_ptr<Shape> shape;
        GLMesh mesh;
    };
    std::unordered_map<PrimitiveType, ShapeMesh> m_meshes;
    void rebuildMeshes();
    int m_p1 = -1, m_p2 = -1;      // last params used
    bool m_glReady = false;

    GLint loc(const std::string &name) const;
    void setFrameUniforms();                              // camera + global + lights
    void setShapeUniforms(const Parsing::RenderShapeData &s);      // model matrix + material

    std::unordered_map<std::string, GLuint> m_textures;   // filename -> GL texture id
    void deleteTextures();

    // FBO (Lab 11)
    FBO m_fbo;                          // canvas the scene is drawn into
    FullscreenQuad m_fullscreen_quad;   // shows the canvas on screen
    GLuint m_texture_shader = 0;        // texture.vert / texture.frag
    int m_fbo_width = 0, m_fbo_height = 0;   // size in real pixels

    void makeFBO();
    void renderScene();
    // draw two textures onto the quad
    void paintTexture(GLuint sceneTex, GLuint bloomTex);

    // Bloom
    FBO m_pingpong[2];                 //GUIDE pingpongFBO[2]
    GLuint m_blur_shader = 0;
    GLuint blurBrightParts();          // return blurred texture

    void setMaterialUniforms(const SceneMaterial &m, GLuint texId);
    // Instancing
    //shapes with the same type + material, drawn together
    struct InstanceBatch {
        PrimitiveType type;
        SceneMaterial material;
        GLuint texId = 0;
        std::vector<glm::mat4> models;
    };
    static const int MAX_INSTANCES = 250;   //my macbook limit
    std::vector<InstanceBatch> m_batches;
    void buildBatches();
    void renderBatches();

    // generated lanterns (hard-coded for final)
    int m_sceneShapeCount = 0;
    int m_lastLanternCount = 0;
    void addGeneratedLanterns();

    // Timing for instance
    double m_timeSum = 0.0;
    int m_timeFrames = 0;
    void timedRenderScene();

};