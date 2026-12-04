#include "shape.h"

#include <algorithm>

void Shape::updateParams(int param1, int param2) {
    m_vertexData = std::vector<float>();
    m_param1 = std::max(param1, minParam1());
    m_param2 = std::max(param2, minParam2());
    setVertexData();
}

void Shape::makeTile(glm::vec3 topLeft, glm::vec3 topRight,
                     glm::vec3 bottomLeft, glm::vec3 bottomRight,
                     glm::vec3 nTopLeft, glm::vec3 nTopRight,
                     glm::vec3 nBottomLeft, glm::vec3 nBottomRight) {
    //triangle 1
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, nTopLeft);
    insertVec3(m_vertexData, bottomLeft);
    insertVec3(m_vertexData, nBottomLeft);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, nBottomRight);

    //triangle 2
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, nTopLeft);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, nBottomRight);
    insertVec3(m_vertexData, topRight);
    insertVec3(m_vertexData, nTopRight);
}

void Shape::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

void Shape::makeCapSlice(float y, bool facingUp, float currentTheta, float nextTheta) {
    glm::vec3 normal(0.f, facingUp ? 1.f : -1.f, 0.f);
    float leftTheta = facingUp ? currentTheta : nextTheta;
    float rightTheta = facingUp ? nextTheta : currentTheta;

    for (int k = 0; k < m_param1; k++) {
        float rIn = m_radius * k / m_param1;
        float rOut = m_radius * (k + 1) / m_param1;
        glm::vec3 tl(rIn * glm::sin(leftTheta), y, rIn * glm::cos(leftTheta));
        glm::vec3 tr(rIn * glm::sin(rightTheta), y, rIn * glm::cos(rightTheta));
        glm::vec3 bl(rOut * glm::sin(leftTheta), y, rOut * glm::cos(leftTheta));
        glm::vec3 br(rOut * glm::sin(rightTheta), y, rOut * glm::cos(rightTheta));
        makeTile(tl, tr, bl, br, normal, normal, normal, normal);
    }
}