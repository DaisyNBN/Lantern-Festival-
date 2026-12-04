#include "cylinder.h"

void Cylinder::makeSideSlice(float currentTheta, float nextTheta) {
    glm::vec3 nCurr(glm::sin(currentTheta), 0.f, glm::cos(currentTheta));
    glm::vec3 nNext(glm::sin(nextTheta), 0.f, glm::cos(nextTheta));

    for (int k = 0; k < m_param1; k++) {
        float yTop = 0.5f - float(k) / m_param1;
        float yBottom = 0.5f - float(k + 1) / m_param1;
        glm::vec3 tl(m_radius * glm::sin(currentTheta), yTop, m_radius * glm::cos(currentTheta));
        glm::vec3 tr(m_radius * glm::sin(nextTheta), yTop, m_radius * glm::cos(nextTheta));
        glm::vec3 bl(m_radius * glm::sin(currentTheta), yBottom, m_radius * glm::cos(currentTheta));
        glm::vec3 br(m_radius * glm::sin(nextTheta), yBottom, m_radius * glm::cos(nextTheta));
        makeTile(tl, tr, bl, br, nCurr, nNext, nCurr, nNext);
    }
}

void Cylinder::setVertexData() {
    float thetaStep = glm::radians(360.f) / m_param2;

    for (int i = 0; i < m_param2; i++) {
        float currentTheta = i * thetaStep;
        float nextTheta = (i + 1) * thetaStep;
        makeCapSlice(0.5f, true, currentTheta, nextTheta);
        makeCapSlice(-0.5f, false, currentTheta, nextTheta);
        makeSideSlice(currentTheta, nextTheta);
    }
}