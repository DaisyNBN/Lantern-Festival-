#include "WaterPlane.h"

void WaterPlane::updateParams(int param1, glm::vec3 position, glm::vec2 size) {
    m_vertexData = std::vector<float>();
    // set min params so shape never disappears
    m_param1 = std::max(1, param1);
    setVertexData(position, size);
}

void WaterPlane::makeTile(glm::vec3 topLeft,
                    glm::vec3 topRight,
                    glm::vec3 bottomLeft,
                    glm::vec3 bottomRight) {
    glm::vec3 norm1 = glm::normalize(glm::cross(bottomRight-bottomLeft, topLeft-bottomLeft));
    glm::vec3 norm2 = glm::normalize(glm::cross(topLeft-topRight, bottomRight-topRight));
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, norm1);
    insertVec2(m_vertexData, glm::vec2(0.f, 1.f));
    insertVec3(m_vertexData, bottomLeft);
    insertVec3(m_vertexData, norm1);
    insertVec2(m_vertexData, glm::vec2(0.f, 0.f));
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, norm1);
    insertVec2(m_vertexData, glm::vec2(1.f, 0.f));
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, norm2);
    insertVec2(m_vertexData, glm::vec2(0.f, 1.f));
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, norm2);
    insertVec2(m_vertexData, glm::vec2(1.f, 0.f));
    insertVec3(m_vertexData, topRight);
    insertVec3(m_vertexData, norm2);
    insertVec2(m_vertexData, glm::vec2(1.f, 1.f));
}

void WaterPlane::setVertexData(glm::vec3 position, glm::vec2 size) {
    makeTile(
        glm::vec3(-size.x/2.f,  0.0f, -size.y/2.f) + position, // if size is 10x10, then topleft is -5.0f, 0.0f, 5.0f
        glm::vec3(size.x/2.f,  0.0f, -size.y/2.f) + position,
        glm::vec3(-size.x/2.f, 0.0f, size.y/2.f) + position,
        glm::vec3(size.x/2.f, 0.0f, size.y/2.f) + position
    );
}

void WaterPlane::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

void WaterPlane::insertVec2(std::vector<float> &data, glm::vec2 v) {
    data.push_back(v.x);
    data.push_back(v.y);
}
