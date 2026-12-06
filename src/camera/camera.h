#pragma once

#include "../utils/scenedata.h"
#include <glm/glm.hpp>

class Camera {
public:
    void init(const SceneCameraData &data, float aspectRatio, float nearPlane, float farPlane);
    void setAspectRatio(float aspectRatio);
    void setPlanes(float nearPlane, float farPlane);

    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix() const;
    glm::vec3 getPosition() const;

    //movement
    void translate(const glm::vec3 &delta);
    void rotate(const glm::vec3 &axis, float angle);
    glm::vec3 getLook() const;
    glm::vec3 getUp() const;
    // place the camera at pos looking toward target (used by camera paths)
    void lookAt(const glm::vec3 &pos, const glm::vec3 &target);

private:
    void updateViewMatrix();
    void updateProjectionMatrix();

    glm::vec3 m_pos = glm::vec3(0.f);
    glm::vec3 m_look = glm::vec3(0.f, 0.f, -1.f);
    glm::vec3 m_up = glm::vec3(0.f, 1.f, 0.f);
    float m_heightAngle = 0.785f;
    float m_aspectRatio = 1.f;
    float m_near = 0.1f;
    float m_far = 100.f;
    glm::mat4 m_viewMatrix = glm::mat4(1.f);
    glm::mat4 m_projMatrix = glm::mat4(1.f);
};