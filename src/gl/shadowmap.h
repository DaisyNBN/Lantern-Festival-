#pragma once

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

// Shadow map for one directional light (the moon) and stores how far away the nearest pixel surface is at each pixel
class ShadowMap {
public:
    void init(int size = 2048);
    void cleanup();
    void resize(int size);

    // lightDir is the direction the light travels
    // places the moon's "camera" from its pov
    void updateLightMatrix(const glm::vec3 &lightDir,
                           const glm::vec3 &sceneCenter,
                           float sceneRadius);

    //will start drawing into the shadow map
    void beginDepthPass();
    // go back to drawing the screen
    void endDepthPass();
    //hand the shadow map to the default.frag
    void bindTexture(GLuint unit) const;

    const glm::mat4 &lightSpaceMatrix() const { return m_lightSpace; }
    int size() const { return m_size; }

    // sphere around every shape, used to size the light's view
    static void boundsFromModelMatrices(const std::vector<glm::mat4> &models,
                                        glm::vec3 &center, float &radius);

private:
    GLuint m_fbo = 0;
    GLuint m_depthTex = 0;
    int m_size = 2048;
    glm::mat4 m_lightSpace{1.f};

    // whatever was bound before the depth pass, so we can put it back
    GLint m_prevFBO = 0;
    GLint m_prevViewport[4] = {0, 0, 0, 0};
};