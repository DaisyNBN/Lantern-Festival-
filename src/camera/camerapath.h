#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>

// p6: a cinematic camera path.
//
// Each keyframe stores a camera position and a point the camera looks at.
// Both are interpolated with centripetal Catmull-Rom splines (smooth, passes
// through every keyframe, no cusps/overshoot when keyframes are unevenly spaced).
// An arc-length table lets the camera move at constant speed along the curve.
struct CameraKeyframe {
    glm::vec3 pos;
    glm::vec3 target;
};

struct CameraPose {
    glm::vec3 pos;
    glm::vec3 target;
};

class CameraPath {
public:
    void addKeyframe(const CameraKeyframe &k);
    void clear();
    void setClosed(bool closed);

    bool load(const std::string &filePath);
    bool save(const std::string &filePath) const;

    int size() const { return int(m_keys.size()); }
    bool closed() const { return m_closed; }
    float length() const { return m_totalLength; }

    // t in [0, 1] over the whole path. With constantSpeed, equal steps in t
    // cover equal distances; without it, every segment takes equal time
    // regardless of its length (useful to show why arc-length matters).
    CameraPose evaluate(float t, bool constantSpeed) const;

private:
    int numSegments() const;
    glm::vec3 point(const std::vector<glm::vec3> &pts, int i) const;
    glm::vec3 evalSpline(const std::vector<glm::vec3> &pts, float u) const;
    void rebuild();
    float arcLengthToU(float s) const;

    std::vector<CameraKeyframe> m_keys;
    std::vector<glm::vec3> m_positions;
    std::vector<glm::vec3> m_targets;
    bool m_closed = false;

    // Arc-length table: m_arcU[i] (global spline parameter) -> m_arcS[i] (distance traveled)
    std::vector<float> m_arcU;
    std::vector<float> m_arcS;
    float m_totalLength = 0.f;
};
