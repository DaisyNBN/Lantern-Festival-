#include "camera.h"

#include <cmath>

//rodrigues' formula
static glm::mat3 rotationMatrix(glm::vec3 u, float angle) {
    float c = std::cos(angle);
    float s = std::sin(angle);
    float t = 1.f - c;
    return glm::mat3(
        glm::vec3(t * u.x * u.x + c, t * u.x * u.y + s * u.z, t * u.x * u.z - s * u.y),
        glm::vec3(t * u.x * u.y - s * u.z, t * u.y * u.y + c, t * u.y * u.z + s * u.x),
        glm::vec3(t * u.x * u.z + s * u.y, t * u.y * u.z - s * u.x, t * u.z * u.z + c));
}

void Camera::init(const SceneCameraData &data, float aspectRatio, float nearPlane, float farPlane) {
    m_pos = glm::vec3(data.pos);
    m_look = glm::vec3(data.look);
    m_up = glm::vec3(data.up);
    m_heightAngle = data.heightAngle;
    m_aspectRatio = aspectRatio;
    m_near = nearPlane;
    m_far = farPlane;
    updateViewMatrix();
    updateProjectionMatrix();
}

void Camera::setAspectRatio(float aspectRatio) {
    m_aspectRatio = aspectRatio;
    updateProjectionMatrix();
}

void Camera::setPlanes(float nearPlane, float farPlane) {
    m_near = nearPlane;
    m_far = farPlane;
    updateProjectionMatrix();
}

glm::mat4 Camera::getViewMatrix() const {
    return m_viewMatrix;
}

glm::mat4 Camera::getProjectionMatrix() const {
    return m_projMatrix;
}

glm::vec3 Camera::getPosition() const {
    return m_pos;
}

void Camera::updateViewMatrix() {
    //camera variables and axis
    glm::vec3 w = -glm::normalize(m_look);
    glm::vec3 v = glm::normalize(m_up - glm::dot(m_up, w) * w);
    glm::vec3 u = glm::cross(v, w);

    //M_rotate
    glm::mat4 rotate(u.x, v.x, w.x, 0.f,
                     u.y, v.y, w.y, 0.f,
                     u.z, v.z, w.z, 0.f,
                     0.f, 0.f, 0.f, 1.f);
    //M_translate
    glm::mat4 translate(1.f, 0.f, 0.f, 0.f,
                        0.f, 1.f, 0.f, 0.f,
                        0.f, 0.f, 1.f, 0.f,
                        -m_pos.x, -m_pos.y, -m_pos.z, 1.f);

    m_viewMatrix = rotate * translate;
}

void Camera::updateProjectionMatrix() {
    float f = 1.f / std::tan(m_heightAngle / 2.f);

    m_projMatrix = glm::mat4(0.f);
    m_projMatrix[0][0] = f / m_aspectRatio;
    m_projMatrix[1][1] = f;
    m_projMatrix[2][2] = -(m_far + m_near) / (m_far - m_near);
    m_projMatrix[2][3] = -1.f;
    m_projMatrix[3][2] = -2.f * m_far * m_near / (m_far - m_near);
}

void Camera::translate(const glm::vec3 &delta) {
    m_pos += delta;
    updateViewMatrix();
}

void Camera::rotate(const glm::vec3 &axis, float angle) {
    glm::mat3 R = rotationMatrix(glm::normalize(axis), angle);
    m_look = R * m_look;
    m_up = R * m_up;
    updateViewMatrix();
}

glm::vec3 Camera::getLook() const {
    return m_look;
}

glm::vec3 Camera::getUp() const {
    return m_up;
}
// Camera path: put the camera at pos, looking at target. Up is reset to world up
// so the flight never rolls, even if mouse rotation had tilted m_up.
void Camera::lookAt(const glm::vec3 &pos, const glm::vec3 &target) {
    m_pos = pos;
    glm::vec3 look = target - pos;
    const glm::vec3 worldUp(0.f, 1.f, 0.f);
    // Keep the previous look direction if the target sits on the camera, or if
    // looking (almost) straight up/down would make the view basis degenerate.
    if (glm::length(look) > 1e-5f) {
        look = glm::normalize(look);
        if (std::abs(glm::dot(look, worldUp)) < 0.999f) {
            m_look = look;
            m_up = worldUp;
        }
    }
    updateViewMatrix();
}
