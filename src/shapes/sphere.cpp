#include "sphere.h"

static const float PI = 3.14159265359f;
static const float TWO_PI = 2.f * PI;

void Sphere::makeWedge(float currentTheta, float nextTheta) {
    float phiStep = glm::radians(180.f / m_param1);

    auto point = [&](float phi, float theta) {
        return glm::vec3( m_radius * glm::sin(phi) * glm::cos(theta),
                          m_radius * glm::cos(phi),
                         -m_radius * glm::sin(phi) * glm::sin(theta));
    };
    auto uvAt = [&](float phi, float theta) {
        return glm::vec2(theta / TWO_PI, 1.f - phi / PI);
    };
    for (int i = 0; i < m_param1; i++) {
        float phi1 = i * phiStep;
        float phi2 = (i + 1) * phiStep;
        glm::vec3 tl = point(phi1, currentTheta), tr = point(phi1, nextTheta);
        glm::vec3 bl = point(phi2, currentTheta), br = point(phi2, nextTheta);
        // sphere normal = direction from center
        makeTile(tl, tr, bl, br,
                 glm::normalize(tl), glm::normalize(tr),
                 glm::normalize(bl), glm::normalize(br),
                 uvAt(phi1, currentTheta), uvAt(phi1, nextTheta),
                 uvAt(phi2, currentTheta), uvAt(phi2, nextTheta));
    }
}

void Sphere::setVertexData() {
    float thetaStep = glm::radians(360.f / m_param2);
    for (int i = 0; i < m_param2; i++) {
        makeWedge(i * thetaStep, (i + 1) * thetaStep);
    }
}
