// Camera path playback / recording (Ke)
#include "realtime.h"
#include "settings.h"
#include <algorithm>
#include <cmath>
#include <iostream>

// Called every tick from timerEvent. While a path is playing it owns the camera.
bool Realtime::updateCameraPath(float deltaTime) {
    if (!m_pathPlaying) return false;
    m_pathT += deltaTime / std::max(settings.pathDuration, 0.1f);
    if (m_pathT >= 1.f) {
        if (settings.pathLoop) {
            m_pathT = std::fmod(m_pathT, 1.f);
        } else {
            m_pathT = 1.f;           // open path: stop on the last keyframe
            m_pathPlaying = false;
            notifyPathChanged();
        }
    }
    applyPathPose();
    return true;
}

void Realtime::applyPathPose() {
    if (m_path.size() == 0) return;
    CameraPose pose = m_path.evaluate(m_pathT, settings.pathConstantSpeed);
    m_camera.lookAt(pose.pos, pose.target);
    m_pathFocus = glm::length(pose.target - pose.pos);
    m_onPath = true;
}

void Realtime::notifyPathChanged() {
    if (onPathChanged) onPathChanged(m_path.size(), m_pathPlaying);
}

bool Realtime::loadCameraPath(const std::string &filePath) {
    if (!m_path.load(filePath)) return false;
    m_path.setClosed(settings.pathLoop);
    std::cout << "Loaded camera path with " << m_path.size() << " keyframes, length "
              << m_path.length() << std::endl;
    resetCameraPath();
    return true;
}

bool Realtime::saveCameraPath(const std::string &filePath) {
    return m_path.save(filePath);
}

// Records the current view: target = a point straight ahead at the current
// DoF focus distance, so the recorded keyframe also captures what's in focus.
void Realtime::addPathKeyframe() {
    glm::vec3 pos = m_camera.getPosition();
    glm::vec3 look = glm::normalize(m_camera.getLook());
    m_path.addKeyframe({pos, pos + look * std::max(settings.focusDist, 1.f)});
    std::cout << "Added keyframe " << m_path.size() << std::endl;
    notifyPathChanged();
}

void Realtime::clearCameraPath() {
    m_path.clear();
    m_pathPlaying = false;
    m_onPath = false;
    m_pathT = 0.f;
    notifyPathChanged();
}

void Realtime::togglePathPlayback() {
    if (m_path.size() == 0) {
        std::cout << "Camera path is empty: load a path or add keyframes (K) first." << std::endl;
        return;
    }
    if (!m_pathPlaying && m_pathT >= 1.f) m_pathT = 0.f;   // replay a finished open path
    m_pathPlaying = !m_pathPlaying;
    if (m_pathPlaying) applyPathPose();
    notifyPathChanged();
    update();
}

void Realtime::resetCameraPath() {
    m_pathPlaying = false;
    m_pathT = 0.f;
    applyPathPose();
    notifyPathChanged();
    update();
}
