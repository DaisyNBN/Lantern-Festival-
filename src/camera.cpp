#include "camera.h"
#include <cmath>

void Camera::init(const SceneCameraData &data, float aspect, float near, float far) {
    m_pos  = glm::vec3(data.pos);
    m_look = glm::vec3(data.look);
    m_up   = glm::vec3(data.up);
    m_heightAngle = data.heightAngle;   // already radians
    m_aspect = aspect;
    m_near = near;
    m_far  = far;
    updateView();
    updateProj();
}

void Camera::setAspect(float aspect) { m_aspect = aspect; updateProj(); }
void Camera::setPlanes(float near, float far) { m_near = near; m_far = far; updateProj(); }

void Camera::updateView() {
    glm::vec3 w = -glm::normalize(m_look);
    glm::vec3 v = glm::normalize(m_up - glm::dot(m_up, w) * w);
    glm::vec3 u = glm::cross(v, w);

    glm::mat4 R(1.f);
    for (int c = 0; c < 3; c++) {
        R[c][0] = u[c];   // row 0 = u
        R[c][1] = v[c];   // row 1 = v
        R[c][2] = w[c];   // row 2 = w
    }
    glm::mat4 T(1.f);
    T[3] = glm::vec4(-m_pos, 1.f);

    m_view = R * T;
}

// Projection  matrix = remap * unhinge * scale
void Camera::updateProj() {
    float tanH = std::tan(m_heightAngle / 2.f);
    float tanW = m_aspect * tanH;

    glm::mat4 S(1.f);
    S[0][0] = 1.f / (m_far * tanW);
    S[1][1] = 1.f / (m_far * tanH);
    S[2][2] = 1.f / m_far;

    float c = -m_near / m_far;
    glm::mat4 U(1.f);
    U[2][2] = 1.f / (1.f + c);
    U[3][2] = -c / (1.f + c);
    U[2][3] = -1.f;
    U[3][3] = 0.f;

    glm::mat4 Z(1.f);
    Z[2][2] = -2.f;
    Z[3][2] = -1.f;

    m_proj = Z * U * S;
}

// Rodrigues rotation matrix
static glm::mat3 rotationMatrix(glm::vec3 u, float angle) {
    u = glm::normalize(u);
    float c = std::cos(angle), s = std::sin(angle), t = 1.f - c;
    // glm is column-major: each line below is one COLUMN
    return glm::mat3(
        t*u.x*u.x + c,      t*u.x*u.y + s*u.z,  t*u.x*u.z - s*u.y,   // column 0
        t*u.x*u.y - s*u.z,  t*u.y*u.y + c,      t*u.y*u.z + s*u.x,   // column 1
        t*u.x*u.z + s*u.y,  t*u.y*u.z - s*u.x,  t*u.z*u.z + c        // column 2
        );
}

void Camera::translate(glm::vec3 delta) {
    m_pos += delta;
    updateView();
}

void Camera::rotate(glm::vec3 axis, float angle) {
    m_look = rotationMatrix(axis, angle) * m_look;   // only look turns, up stays
    updateView();                                    // view re-orthogonalizes u,v,w
}