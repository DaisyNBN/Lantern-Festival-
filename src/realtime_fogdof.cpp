// Real-time fog + screen-space depth of field (Ke)
// Pipeline in paintGL:
//   scene -> m_fbo (HDR color, bright parts, depth TEXTURE)
//   -> fog (m_fogFbo: fogged color + fogged bright parts)
//   -> bloom blur of the fogged bright parts
//   -> depth of field on (color + bloom), still HDR (m_dofFbo)
//   -> tone mapping to the screen (paintTexture)
#include "realtime.h"
#include "settings.h"

void Realtime::makeFogDofFBOs() {
    m_fogFbo.destroy();
    m_fogFbo.create(m_fboWidth, m_fboHeight, GL_RGBA16F, false, 2);
    m_dofFbo.destroy();
    m_dofFbo.create(m_fboWidth, m_fboHeight, GL_RGBA16F, false);
}

// Fog (or the depth-buffer view) on the HDR scene. Writes 2 outputs:
// fogged color -> attachment 0, fogged bright parts -> attachment 1
void Realtime::applyFog(GLuint sceneTex, GLuint brightTex) {
    m_fogShader.bind();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, brightTex);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_fbo.depthTexture());
    m_fogShader.setInt("colorTex", 0);
    m_fogShader.setInt("brightTex", 1);
    m_fogShader.setInt("depthTex", 2);

    m_fogShader.setFloat("nearPlane", settings.nearPlane);
    m_fogShader.setFloat("farPlane", settings.farPlane);
    m_fogShader.setMat4("invProj", glm::inverse(m_camera.getProjectionMatrix()));
    m_fogShader.setInt("showDepth", settings.showDepth);
    m_fogShader.setInt("fogEnabled", settings.fogEnabled);
    m_fogShader.setInt("fogMode", settings.fogMode);
    m_fogShader.setFloat("fogDensity", settings.fogDensity);
    m_fogShader.setFloat("fogStart", settings.fogStart);
    m_fogShader.setFloat("fogEnd", settings.fogEnd);
    m_fogShader.setVec3("fogColor", glm::vec3(settings.fogColor[0], settings.fogColor[1], settings.fogColor[2]));

    m_fullscreenQuad.draw();

    for (int unit : {2, 1, 0}) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    m_fogShader.unbind();
}

// Depth of field on the HDR image (bloom added inside, so glow blurs with its lantern)
void Realtime::applyDof(GLuint sceneTex, GLuint bloomTex) {
    m_dofShader.bind();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, bloomTex);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_fbo.depthTexture());
    m_dofShader.setInt("colorTex", 0);
    m_dofShader.setInt("bloomTex", 1);
    m_dofShader.setInt("depthTex", 2);
    m_dofShader.setInt("addBloom", bloomTex != 0);

    m_dofShader.setFloat("nearPlane", settings.nearPlane);
    m_dofShader.setFloat("farPlane", settings.farPlane);
    m_dofShader.setVec2("texelSize", glm::vec2(1.f / m_fboWidth, 1.f / m_fboHeight));
    // keep the camera path's look target in focus
    const bool autoFocus = settings.pathAutoFocus && m_onPath;
    m_dofShader.setFloat("focusDist", autoFocus ? m_pathFocus : settings.focusDist);
    m_dofShader.setFloat("aperture", settings.aperture);
    m_dofShader.setFloat("maxBlur", settings.maxBlur);
    m_dofShader.setFloat("sampleStep", settings.dofSampleStep);
    m_dofShader.setInt("showCoC", settings.showCoC);

    m_fullscreenQuad.draw();

    for (int unit : {2, 1, 0}) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    m_dofShader.unbind();
}
