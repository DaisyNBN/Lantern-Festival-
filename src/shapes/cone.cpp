#include "cone.h"

void Cone::makeSlopeSlice(float currentTheta, float nextTheta){
    int n = m_param1;
    glm::vec3 nCurr = glm::normalize(glm::vec3(glm::sin(currentTheta), 0.5f, glm::cos(currentTheta)));
    glm::vec3 nNext = glm::normalize(glm::vec3(glm::sin(nextTheta), 0.5f, glm::cos(nextTheta)));
    float midTheta = (currentTheta + nextTheta) / 2.f;
    glm::vec3 nTip = glm::normalize(glm::vec3(glm::sin(midTheta), 0.5f, glm::cos(midTheta)));

    for (int k = 0; k < n; k++) {
        float t0 = float(k) / n;
        float t1 = float(k + 1) / n;
        float r0 = m_radius * t0;
        float y0 = 0.5f - t0;
        float r1 = m_radius * t1;
        float y1 = 0.5f - t1;
        glm::vec3 tl(r0 * glm::sin(currentTheta), y0, r0 * glm::cos(currentTheta));
        glm::vec3 tr(r0 * glm::sin(nextTheta), y0, r0 * glm::cos(nextTheta));
        glm::vec3 bl(r1 * glm::sin(currentTheta), y1, r1 * glm::cos(currentTheta));
        glm::vec3 br(r1 * glm::sin(nextTheta), y1, r1 * glm::cos(nextTheta));

        if (k == 0) {
            makeTile(tl, tr, bl, br, nTip, nTip, nCurr, nNext);
        } else {
            makeTile(tl, tr, bl, br, nCurr, nNext, nCurr, nNext);
        }
    }
}

void Cone::setVertexData() {
    float thetaStep = glm::radians(360.f) / m_param2;
    for (int i = 0; i < m_param2; i++) {
        float currentTheta = i * thetaStep;
        float nextTheta = (i + 1) * thetaStep;
        makeCapSlice(-0.5f, false, currentTheta, nextTheta);
        makeSlopeSlice(currentTheta, nextTheta);
    }
}