#pragma once

#include <vector>
#include <glm/glm.hpp>

class Shape
{
public:
    virtual ~Shape() = default;
    void updateParams(int param1, int param2);
    const std::vector<float> &generateShape() const { return m_vertexData; }

protected:
    virtual void setVertexData() = 0;
    virtual int minParam1() const {
        return 1;
    }
    virtual int minParam2() const {
        return 1;
    }
    void makeCapSlice(float y, bool facingUp, float currentTheta, float nextTheta);
    void insertVec3(std::vector<float> &data, glm::vec3 v);
    void insertVec2(std::vector<float> &data, glm::vec2 v);
    void makeTile(glm::vec3 topLeft, glm::vec3 topRight,
                  glm::vec3 bottomLeft, glm::vec3 bottomRight,
                  glm::vec3 nTopLeft, glm::vec3 nTopRight,
                  glm::vec3 nBottomLeft, glm::vec3 nBottomRight,
                  glm::vec2 uvTopLeft, glm::vec2 uvTopRight,
                  glm::vec2 uvBottomLeft, glm::vec2 uvBottomRight);

    static float sideU(float theta);

    std::vector<float> m_vertexData;
    int m_param1;
    int m_param2;
    float m_radius = 0.5;
};
