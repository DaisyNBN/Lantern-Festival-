#pragma once
#include <glm/glm.hpp>
#include "utils/scenedata.h"

class Camera {
public:
    void init(const SceneCameraData &data, float aspect, float near, float far);
    void setAspect(float aspect);
    void setPlanes(float near, float far);

    glm::mat4 getView() const { return m_view; }
    glm::mat4 getProj() const { return m_proj; }
    glm::vec3 getPos()  const { return m_pos; }
    glm::vec3 getLook()  const { return glm::normalize(m_look); }
    glm::vec3 getRight() const { return glm::normalize(glm::cross(m_look, m_up)); }
    void translate(glm::vec3 delta);
    void rotate(glm::vec3 axis, float angle);

private:
    void updateView();
    void updateProj();

    glm::vec3 m_pos, m_look, m_up;
    float m_heightAngle = 0.f;
    float m_aspect = 1.f, m_near = 0.1f, m_far = 100.f;
    glm::mat4 m_view{1.f}, m_proj{1.f};
};