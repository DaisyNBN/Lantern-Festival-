#include "shape.h"

#include <algorithm>

static const float PI = 3.14159265359f;
static const float TWO_PI = 2.f * PI;

float Shape::sideU(float theta) { return 1.f - theta / TWO_PI; }

void Shape::updateParams(int param1, int param2) {
    m_vertexData = std::vector<float>();
    m_param1 = std::max(param1, minParam1());
    m_param2 = std::max(param2, minParam2());
    setVertexData();
}

void Shape::makeTile(glm::vec3 topLeft, glm::vec3 topRight,
                     glm::vec3 bottomLeft, glm::vec3 bottomRight,
                     glm::vec3 nTopLeft, glm::vec3 nTopRight,
                     glm::vec3 nBottomLeft, glm::vec3 nBottomRight,
                     glm::vec2 uvTopLeft, glm::vec2 uvTopRight,
                     glm::vec2 uvBottomLeft, glm::vec2 uvBottomRight) {
    //triangle 1
    insertVec3(m_vertexData, topLeft);     insertVec3(m_vertexData, nTopLeft);     insertVec2(m_vertexData, uvTopLeft);
    insertVec3(m_vertexData, bottomLeft);  insertVec3(m_vertexData, nBottomLeft);  insertVec2(m_vertexData, uvBottomLeft);
    insertVec3(m_vertexData, bottomRight); insertVec3(m_vertexData, nBottomRight); insertVec2(m_vertexData, uvBottomRight);

    //triangle 2
    insertVec3(m_vertexData, topLeft);     insertVec3(m_vertexData, nTopLeft);     insertVec2(m_vertexData, uvTopLeft);
    insertVec3(m_vertexData, bottomRight); insertVec3(m_vertexData, nBottomRight); insertVec2(m_vertexData, uvBottomRight);
    insertVec3(m_vertexData, topRight);    insertVec3(m_vertexData, nTopRight);    insertVec2(m_vertexData, uvTopRight);
}

void Shape::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

void Shape::insertVec2(std::vector<float> &data, glm::vec2 v) {
    data.push_back(v.x);
    data.push_back(v.y);
}

void Shape::makeCapSlice(float y, bool facingUp, float currentTheta, float nextTheta) {
    glm::vec3 n(0.f, facingUp ? 1.f : -1.f, 0.f);
    // auto capUV = [&](glm::vec3 p) {
    //     return glm::vec2(p.x + 0.5f, facingUp ? -p.z + 0.5f : p.z + 0.5f);
    // };
    // caps use one plain spot of the texture
    auto capUV = [&](glm::vec3 p) {
        return glm::vec2(0.25f, facingUp ? 0.9f : 0.12f);
    };
    float rStep = m_radius / m_param1;

    for (int i = 0; i < m_param1; i++) {
        float r1 = i * rStep;
        float r2 = (i + 1) * rStep;
        glm::vec3 innerCur (r1 * glm::cos(currentTheta), y, r1 * glm::sin(currentTheta));
        glm::vec3 innerNext(r1 * glm::cos(nextTheta),    y, r1 * glm::sin(nextTheta));
        glm::vec3 outerCur (r2 * glm::cos(currentTheta), y, r2 * glm::sin(currentTheta));
        glm::vec3 outerNext(r2 * glm::cos(nextTheta),    y, r2 * glm::sin(nextTheta));

        if (facingUp) makeTile(innerNext, innerCur, outerNext, outerCur, n, n, n, n,
                               capUV(innerNext), capUV(innerCur), capUV(outerNext), capUV(outerCur));
        else          makeTile(innerCur, innerNext, outerCur, outerNext, n, n, n, n,
                               capUV(innerCur), capUV(innerNext), capUV(outerCur), capUV(outerNext));
    }
}
