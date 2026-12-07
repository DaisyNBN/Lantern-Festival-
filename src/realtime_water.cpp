#include "realtime.h"

#include "settings.h"
#include "shapes/WaterPlane.h"

#include <algorithm>

void Realtime::initializeWater() {
    m_waterShader.load(":/resources/shaders/water.vert", ":/resources/shaders/water.frag");
    m_waterMesh.create();
    m_waterTexture = loadTexture(":/resources/images/waternormals.jpg");
    m_waterHeightTexture = loadTexture(":/resources/images/water_height.png");

    m_waterShader.bind();
    m_waterShader.setInt("water_texture", 0);
    m_waterShader.setInt("water_height", 1);
    m_waterShader.unbind();
}

void Realtime::cleanupWater() {
    m_waterShader.destroy();
    m_waterMesh.destroy();
    if (m_waterTexture) glDeleteTextures(1, &m_waterTexture);
    if (m_waterHeightTexture) glDeleteTextures(1, &m_waterHeightTexture);
    m_waterTexture = 0;
    m_waterHeightTexture = 0;
}

void Realtime::updateWaterMesh() {
    if (!m_hasWater) return;

    WaterPlane waterPlane;
    waterPlane.updateParams(settings.shapeParameter1,
                            m_renderData.waterData.position,
                            m_renderData.waterData.size);
    m_waterMesh.upload(waterPlane.generateShape());
}

void Realtime::renderWater() {
    if (!m_hasWater) return;

    m_waterShader.bind();
    m_waterShader.setMat4("viewMatrix", m_camera.getViewMatrix());
    m_waterShader.setMat4("projectionMatrix", m_camera.getProjectionMatrix());
    m_waterShader.setVec3("camPos", m_camera.getPosition());
    m_waterShader.setFloat("ka", m_renderData.globalData.ka);
    m_waterShader.setFloat("kd", m_renderData.globalData.kd);
    m_waterShader.setFloat("ks", m_renderData.globalData.ks);

    m_shadowMap.bindTexture(SHADOW_TEX_UNIT);
    m_waterShader.setInt("u_shadowMap", SHADOW_TEX_UNIT);
    m_waterShader.setMat4("u_lightSpaceMatrix", m_shadowMap.lightSpaceMatrix());
    m_waterShader.setInt("u_shadowsEnabled", settings.shadowsEnabled && m_shadowLightIndex >= 0);
    m_waterShader.setInt("u_shadowLightIndex", m_shadowLightIndex);
    m_waterShader.setFloat("u_shadowBias", settings.shadowBias);
    m_waterShader.setInt("u_pcfRadius", settings.pcfRadius);
    float pcfStep = settings.shadowSoftness / (2.f * m_sceneRadius)
                    / std::max(settings.pcfRadius, 1);
    m_waterShader.setFloat("u_pcfStep", pcfStep);

    const SceneMaterial &material = m_renderData.waterData.material;
    m_waterShader.setVec3("cAmbient", glm::vec3(material.cAmbient));
    m_waterShader.setVec3("cDiffuse", glm::vec3(material.cDiffuse));
    m_waterShader.setVec3("cSpecular", glm::vec3(material.cSpecular));
    m_waterShader.setFloat("shininess", material.shininess);

    int numLights = std::min(int(m_renderData.lights.size()), 8);
    m_waterShader.setInt("numLights", numLights);
    for (int i = 0; i < numLights; i++) {
        const SceneLightData &light = m_renderData.lights[i];
        std::string prefix = "lights[" + std::to_string(i) + "].";
        int type = 0;
        switch (light.type) {
        case LightType::LIGHT_DIRECTIONAL: type = 0; break;
        case LightType::LIGHT_POINT: type = 1; break;
        case LightType::LIGHT_SPOT: type = 2; break;
        }
        m_waterShader.setInt(prefix + "type", type);
        m_waterShader.setVec3(prefix + "color", glm::vec3(light.color));
        m_waterShader.setVec3(prefix + "pos", glm::vec3(light.pos));
        m_waterShader.setVec3(prefix + "dir", glm::vec3(light.dir));
        m_waterShader.setVec3(prefix + "function", light.function);
        m_waterShader.setFloat(prefix + "angle", light.angle);
        m_waterShader.setFloat(prefix + "penumbra", light.penumbra);
    }

    m_waterShader.setInt("useNormalMapping", settings.useNormalMapping);
    m_waterShader.setInt("useBumpMapping", settings.useBumpMapping);
    m_waterShader.setFloat("bumpStrength", settings.bumpStrength);
    m_waterShader.setInt("useSimpleScroll", settings.useSimpleScroll);
    m_waterShader.setInt("useComplexScroll", settings.useComplexScroll);
    m_waterShader.setFloat("complexScrollTime", m_complexScrollTime);
    m_waterShader.setFloat("simpleScrollTime", m_simpleScrollTime);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_waterTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_waterHeightTexture);
    m_waterMesh.draw();

    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    m_waterShader.unbind();
}

void Realtime::updateWaterAnimation(float deltaTime) {
    if (!m_hasWater) return;
    if (settings.useComplexScroll) {
        m_complexScrollTime += deltaTime;
    } else if (settings.useSimpleScroll) {
        m_simpleScrollTime += deltaTime;
    }
}