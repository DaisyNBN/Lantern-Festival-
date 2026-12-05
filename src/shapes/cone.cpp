#include "cone.h"

glm::vec3 Cone::calcNorm(glm::vec3 pt) {
    return glm::normalize(glm::vec3(2.f * pt.x,
                                    -0.25f * (2.f * pt.y - 1.f),
                                    2.f * pt.z));
}

void Cone::makeSlopeSlice(float currentTheta, float nextTheta) {
    // t = 0 at the tip, t = 1 at the base edge
    auto point = [&](float t, float theta) {
        float r = m_radius * t;
        return glm::vec3(r * glm::cos(theta), 0.5f - t, r * glm::sin(theta));
    };

    // tip normal points toward the middle of this wedge
    float midTheta = (currentTheta + nextTheta) / 2.f;
    glm::vec3 tipNormal = glm::normalize(glm::vec3(glm::cos(midTheta), 0.5f, glm::sin(midTheta)));
    auto uvAt = [&](glm::vec3 p, float theta) {
        return glm::vec2(sideU(theta), p.y + 0.5f);
    };

    float tStep = 1.f / m_param1;
    for (int i = 0; i < m_param1; i++) {
        float t1 = i * tStep;
        float t2 = (i + 1) * tStep;
        glm::vec3 tl = point(t1, nextTheta), tr = point(t1, currentTheta);
        glm::vec3 bl = point(t2, nextTheta), br = point(t2, currentTheta);

        glm::vec3 nTL = (i == 0) ? tipNormal : calcNorm(tl);
        glm::vec3 nTR = (i == 0) ? tipNormal : calcNorm(tr);
        makeTile(tl, tr, bl, br, nTL, nTR, calcNorm(bl), calcNorm(br),
                 uvAt(tl, nextTheta), uvAt(tr, currentTheta),
                 uvAt(bl, nextTheta), uvAt(br, currentTheta));
    }
}

void Cone::setVertexData() {
    float thetaStep = glm::radians(360.f / m_param2);
    for (int i = 0; i < m_param2; i++) {
        float cur = i * thetaStep, next = (i + 1) * thetaStep;
        makeCapSlice(-0.5f, false, cur, next);   // bottom cap (base class)
        makeSlopeSlice(cur, next);               // side
    }
}
