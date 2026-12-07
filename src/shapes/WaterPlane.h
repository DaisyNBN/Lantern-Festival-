#pragma once

#include <vector>
#include <glm/glm.hpp>

class WaterPlane
{
public:
    void updateParams(int param1, glm::vec3 position, glm::vec2 size);
    std::vector<float> generateShape() { return m_vertexData; }

private:
    void insertVec3(std::vector<float> &data, glm::vec3 v);
    void insertVec2(std::vector<float> &data, glm::vec2 v);
    void setVertexData(glm::vec3 position, glm::vec2 size);
    void makeTile(glm::vec3 topLeft,
                  glm::vec3 topRight,
                  glm::vec3 bottomLeft,
                  glm::vec3 bottomRight);

    std::vector<float> m_vertexData;
    int m_param1;
};
