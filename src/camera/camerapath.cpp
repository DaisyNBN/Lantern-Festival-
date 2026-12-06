#include "camerapath.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
constexpr float kAlpha = 0.5f;  // 0.5 = centripetal Catmull-Rom
constexpr int kSamplesPerSegment = 200; // arc-length table resolution

// Knot spacing for centripetal Catmull-Rom: |p1 - p0|^alpha.
// Guarded so repeated keyframes don't divide by zero.
float knotInterval(const glm::vec3 &a, const glm::vec3 &b) {
    float d = std::pow(glm::length(b - a), kAlpha);
    return d < 1e-4f ? 1.f : d;
}

// Centripetal Catmull-Rom between p1 and p2 at local s in [0, 1]
// (Barry-Goldman pyramidal formulation).
glm::vec3 catmullRom(const glm::vec3 &p0, const glm::vec3 &p1,
                     const glm::vec3 &p2, const glm::vec3 &p3, float s) {
    float t0 = 0.f;
    float t1 = t0 + knotInterval(p0, p1);
    float t2 = t1 + knotInterval(p1, p2);
    float t3 = t2 + knotInterval(p2, p3);
    float t = t1 + (t2 - t1) * s;

    glm::vec3 a1 = (t1 - t) / (t1 - t0) * p0 + (t - t0) / (t1 - t0) * p1;
    glm::vec3 a2 = (t2 - t) / (t2 - t1) * p1 + (t - t1) / (t2 - t1) * p2;
    glm::vec3 a3 = (t3 - t) / (t3 - t2) * p2 + (t - t2) / (t3 - t2) * p3;
    glm::vec3 b1 = (t2 - t) / (t2 - t0) * a1 + (t - t0) / (t2 - t0) * a2;
    glm::vec3 b2 = (t3 - t) / (t3 - t1) * a2 + (t - t1) / (t3 - t1) * a3;
    return (t2 - t) / (t2 - t1) * b1 + (t - t1) / (t2 - t1) * b2;
}

glm::vec3 readVec3(const QJsonValue &v) {
    QJsonArray a = v.toArray();
    return glm::vec3(a[0].toDouble(), a[1].toDouble(), a[2].toDouble());
}

QJsonArray writeVec3(const glm::vec3 &v) {
    return QJsonArray{v.x, v.y, v.z};
}
} // namespace

void CameraPath::addKeyframe(const CameraKeyframe &k) {
    m_keys.push_back(k);
    rebuild();
}

void CameraPath::clear() {
    m_keys.clear();
    rebuild();
}

void CameraPath::setClosed(bool closed) {
    if (closed == m_closed) return;
    m_closed = closed;
    rebuild();
}

int CameraPath::numSegments() const {
    int n = size();
    if (n < 2) return 0;
    return m_closed ? n : n - 1;
}

// Control point i, with indices outside [0, n) handled per path type:
// closed paths wrap around; open paths extrapolate a phantom point so the
// first and last segments still have 4 distinct control points.
glm::vec3 CameraPath::point(const std::vector<glm::vec3> &pts, int i) const {
    int n = int(pts.size());
    if (m_closed) return pts[((i % n) + n) % n];
    if (i < 0) return 2.f * pts[0] - pts[1];
    if (i >= n) return 2.f * pts[n - 1] - pts[n - 2];
    return pts[i];
}

// u in [0, numSegments()]: integer part = segment, fractional part = local s.
glm::vec3 CameraPath::evalSpline(const std::vector<glm::vec3> &pts, float u) const {
    int segs = numSegments();
    u = std::clamp(u, 0.f, float(segs));
    int i = std::min(int(std::floor(u)), segs - 1);
    float s = u - float(i);
    return catmullRom(point(pts, i - 1), point(pts, i), point(pts, i + 1), point(pts, i + 2), s);
}

void CameraPath::rebuild() {
    m_positions.clear();
    m_targets.clear();
    for (const CameraKeyframe &k : m_keys) {
        m_positions.push_back(k.pos);
        m_targets.push_back(k.target);
    }

    m_arcU.clear();
    m_arcS.clear();
    m_totalLength = 0.f;
    int segs = numSegments();
    if (segs == 0) return;

    // Sample the position curve densely and accumulate chord lengths.
    int samples = segs * kSamplesPerSegment;
    glm::vec3 prev = evalSpline(m_positions, 0.f);
    m_arcU.push_back(0.f);
    m_arcS.push_back(0.f);
    for (int j = 1; j <= samples; j++) {
        float u = float(segs) * float(j) / float(samples);
        glm::vec3 p = evalSpline(m_positions, u);
        m_totalLength += glm::length(p - prev);
        m_arcU.push_back(u);
        m_arcS.push_back(m_totalLength);
        prev = p;
    }
}

// Inverts the arc-length table: distance traveled -> spline parameter.
float CameraPath::arcLengthToU(float s) const {
    if (m_totalLength <= 0.f) return 0.f;
    s = std::clamp(s, 0.f, m_totalLength);
    auto it = std::lower_bound(m_arcS.begin(), m_arcS.end(), s);
    if (it == m_arcS.begin()) return m_arcU.front();
    if (it == m_arcS.end()) return m_arcU.back();
    size_t hi = size_t(it - m_arcS.begin());
    size_t lo = hi - 1;
    float span = m_arcS[hi] - m_arcS[lo];
    float f = span > 0.f ? (s - m_arcS[lo]) / span : 0.f;
    return m_arcU[lo] + f * (m_arcU[hi] - m_arcU[lo]);
}

CameraPose CameraPath::evaluate(float t, bool constantSpeed) const {
    if (m_keys.empty()) return {glm::vec3(0.f), glm::vec3(0.f, 0.f, -1.f)};
    if (m_keys.size() == 1) return {m_keys[0].pos, m_keys[0].target};

    t = std::clamp(t, 0.f, 1.f);
    // If the whole path has zero length (all keyframes at the same spot),
    // fall back to uniform timing so the look target can still move.
    float u = (constantSpeed && m_totalLength > 0.f)
                  ? arcLengthToU(t * m_totalLength)
                  : t * float(numSegments());
    return {evalSpline(m_positions, u), evalSpline(m_targets, u)};
}

// File format:
// { "keyframes": [ { "position": [x, y, z], "target": [x, y, z] }, ... ] }
bool CameraPath::load(const std::string &filePath) {
    QFile file(QString::fromStdString(filePath));
    if (!file.open(QIODevice::ReadOnly)) {
        std::cerr << "Could not open camera path " << filePath << std::endl;
        return false;
    }
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        std::cerr << "Invalid camera path JSON: " << err.errorString().toStdString() << std::endl;
        return false;
    }
    std::vector<CameraKeyframe> keys;
    for (const QJsonValue &v : doc.object()["keyframes"].toArray()) {
        QJsonObject o = v.toObject();
        if (!o.contains("position") || !o.contains("target")) {
            std::cerr << "Camera path keyframe missing position/target" << std::endl;
            return false;
        }
        keys.push_back({readVec3(o["position"]), readVec3(o["target"])});
    }
    m_keys = keys;
    rebuild();
    return true;
}

bool CameraPath::save(const std::string &filePath) const {
    QJsonArray arr;
    for (const CameraKeyframe &k : m_keys) {
        arr.append(QJsonObject{{"position", writeVec3(k.pos)}, {"target", writeVec3(k.target)}});
    }
    QFile file(QString::fromStdString(filePath));
    if (!file.open(QIODevice::WriteOnly)) {
        std::cerr << "Could not write camera path " << filePath << std::endl;
        return false;
    }
    file.write(QJsonDocument(QJsonObject{{"keyframes", arr}}).toJson());
    return true;
}
