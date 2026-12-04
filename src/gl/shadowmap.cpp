#include "shadowmap.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>

void ShadowMap::init(int size) {
    m_size = size;

    // depth-only texture
    glGenTextures(1, &m_depthTex);
    glBindTexture(GL_TEXTURE_2D, m_depthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, m_size, m_size, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    // nearest: blending two depths gives a depth that doesn't exist
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // outside the map = depth 1.0 = lit
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[] = {1.f, 1.f, 1.f, 1.f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    glBindTexture(GL_TEXTURE_2D, 0);

    GLint prevFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFBO);

    // FBO with only a depth attachment, no color
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depthTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "ShadowMap: framebuffer incomplete" << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, prevFBO);
}

void ShadowMap::cleanup() {
    if (m_fbo)      glDeleteFramebuffers(1, &m_fbo);
    if (m_depthTex) glDeleteTextures(1, &m_depthTex);
    m_fbo = 0;
    m_depthTex = 0;
}

void ShadowMap::resize(int size) {
    cleanup();
    init(size);
}

void ShadowMap::updateLightMatrix(const glm::vec3 &lightDir,
                                  const glm::vec3 &sceneCenter,
                                  float sceneRadius) {
    glm::vec3 dir = glm::normalize(lightDir);
    // lookAt breaks if up is parallel to the view direction
    glm::vec3 up = (std::abs(dir.y) > 0.99f) ? glm::vec3(0.f, 0.f, 1.f)
                                             : glm::vec3(0.f, 1.f, 0.f);

    // a directional light has no position, so back up out of the scene
    glm::vec3 eye = sceneCenter - dir * (2.f * sceneRadius);
    glm::mat4 view = glm::lookAt(eye, sceneCenter, up);

    // ortho: the moon's rays are parallel
    float r = sceneRadius;
    glm::mat4 proj = glm::ortho(-r, r, -r, r, 0.5f * r, 3.5f * r);

    m_lightSpace = proj * view;
}

void ShadowMap::beginDepthPass() {
    // remember the screen (or Save Image's FBO) and its viewport
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &m_prevFBO);
    glGetIntegerv(GL_VIEWPORT, m_prevViewport);

    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_size, m_size);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    // nudge depths away from the light to cut down on acne
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.f, 4.f);
}

void ShadowMap::endDepthPass() {
    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, m_prevFBO);
    glViewport(m_prevViewport[0], m_prevViewport[1], m_prevViewport[2], m_prevViewport[3]);
}

void ShadowMap::bindTexture(GLuint unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, m_depthTex);
    glActiveTexture(GL_TEXTURE0);
}

void ShadowMap::boundsFromModelMatrices(const std::vector<glm::mat4> &models,
                                        glm::vec3 &center, float &radius) {
    if (models.empty()) { center = glm::vec3(0.f); radius = 1.f; return; }

    // every primitive fits in the unit cube before its ctm
    glm::vec3 mn(1e30f), mx(-1e30f);
    for (const glm::mat4 &m : models) {
        for (int i = 0; i < 8; ++i) {
            glm::vec4 corner((i & 1) ? 0.5f : -0.5f,
                             (i & 2) ? 0.5f : -0.5f,
                             (i & 4) ? 0.5f : -0.5f, 1.f);
            glm::vec3 p = glm::vec3(m * corner);
            mn = glm::min(mn, p);
            mx = glm::max(mx, p);
        }
    }
    center = 0.5f * (mn + mx);
    radius = std::max(0.5f * glm::length(mx - mn), 0.001f);
}
