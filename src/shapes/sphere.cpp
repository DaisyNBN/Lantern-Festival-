#include "sphere.h"

void Sphere::makeWedge(float currentTheta, float nextTheta) {
    float phiStep = glm::radians(180.f) / m_param1;

    for (int i = 0; i < m_param1; i++) {
        float currPhi = i * phiStep;
        float nextPhi = (i + 1) * phiStep;
        glm::vec3 tl(m_radius * glm::sin(currPhi) * glm::sin(currentTheta), m_radius * glm::cos(currPhi), m_radius * glm::sin(currPhi) * glm::cos(currentTheta));
        glm::vec3 tr(m_radius * glm::sin(currPhi) * glm::sin(nextTheta), m_radius * glm::cos(currPhi), m_radius * glm::sin(currPhi) * glm::cos(nextTheta));
        glm::vec3 bl(m_radius * glm::sin(nextPhi) * glm::sin(currentTheta),m_radius * glm::cos(nextPhi), m_radius * glm::sin(nextPhi) * glm::cos(currentTheta));
        glm::vec3 br(m_radius * glm::sin(nextPhi) * glm::sin(nextTheta),m_radius * glm::cos(nextPhi), m_radius * glm::sin(nextPhi) * glm::cos(nextTheta));

        makeTile(tl, tr, bl, br, glm::normalize(tl), glm::normalize(tr), glm::normalize(bl), glm::normalize(br));
    }
}

void Sphere::setVertexData() {
    float thetaStep = glm::radians(360.f) / m_param2;

    for (int i = 0; i < m_param2; i++) {
        float currentTheta = i * thetaStep;
        float nextTheta = (i+1) * thetaStep;
        makeWedge(currentTheta, nextTheta);
    }
}