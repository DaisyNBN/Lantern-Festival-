#include "cylinder.h"

void Cylinder::makeSideSlice(float currentTheta, float nextTheta) {
    // side normal = (cos θ, 0, sin θ), points straight out
    glm::vec3 nCur (glm::cos(currentTheta), 0.f, glm::sin(currentTheta));
    glm::vec3 nNext(glm::cos(nextTheta),    0.f, glm::sin(nextTheta));

    float yStep = 1.f / m_param1;
    for (int i = 0; i < m_param1; i++) {
        float y1 = 0.5f - i * yStep;   // upper edge
        float y2 = y1 - yStep;         // lower edge

        glm::vec3 tl = m_radius * nNext + glm::vec3(0.f, y1, 0.f);
        glm::vec3 tr = m_radius * nCur  + glm::vec3(0.f, y1, 0.f);
        glm::vec3 bl = m_radius * nNext + glm::vec3(0.f, y2, 0.f);
        glm::vec3 br = m_radius * nCur  + glm::vec3(0.f, y2, 0.f);

        makeTile(tl, tr, bl, br, nNext, nCur, nNext, nCur,
                 {sideU(nextTheta), y1 + 0.5f}, {sideU(currentTheta), y1 + 0.5f},
                 {sideU(nextTheta), y2 + 0.5f}, {sideU(currentTheta), y2 + 0.5f});
    }
}

void Cylinder::setVertexData() {
    float thetaStep = glm::radians(360.f / m_param2);
    for (int i = 0; i < m_param2; i++) {
        float cur = i * thetaStep, next = (i + 1) * thetaStep;
        makeCapSlice( 0.5f, true,  cur, next);   // top cap
        makeCapSlice(-0.5f, false, cur, next);   // bottom cap
        makeSideSlice(cur, next);
    }
}
