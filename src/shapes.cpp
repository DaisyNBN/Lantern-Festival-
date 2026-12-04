#include "shapes.h"
static const float PI = 3.14159265359f;
static const float TWO_PI = 2.f * PI;

static float sideU(float theta) { return 1.f - theta / TWO_PI; }

void Shape::insertVec3(glm::vec3 v) {
    m_vertexData.push_back(v.x);
    m_vertexData.push_back(v.y);
    m_vertexData.push_back(v.z);
}
void Shape::insertVec2(glm::vec2 v) {
    m_vertexData.push_back(v.x);
    m_vertexData.push_back(v.y);
}

void Shape::makeTile(glm::vec3 tl, glm::vec3 tr, glm::vec3 bl, glm::vec3 br,
                     glm::vec3 nTL, glm::vec3 nTR, glm::vec3 nBL, glm::vec3 nBR,
                     glm::vec2 uvTL, glm::vec2 uvTR, glm::vec2 uvBL, glm::vec2 uvBR) {
    // triangle 1: TL -> BL -> BR
    insertVec3(tl); insertVec3(nTL); insertVec2(uvTL);
    insertVec3(bl); insertVec3(nBL); insertVec2(uvBL);
    insertVec3(br); insertVec3(nBR); insertVec2(uvBR);
    // triangle 2: TL -> BR -> TR
    insertVec3(tl); insertVec3(nTL); insertVec2(uvTL);
    insertVec3(br); insertVec3(nBR); insertVec2(uvBR);
    insertVec3(tr); insertVec3(nTR); insertVec2(uvTR);
}

void Shape::makeCapSlice(float y, bool facingUp, float currentTheta, float nextTheta) {
    glm::vec3 n(0.f, facingUp ? 1.f : -1.f, 0.f);
    auto capUV = [&](glm::vec3 p) {
        return glm::vec2(p.x + 0.5f, facingUp ? -p.z + 0.5f : p.z + 0.5f);
    };
    float rStep = m_radius / m_param1;

    for (int i = 0; i < m_param1; i++) {
        float r1 = i * rStep;
        float r2 = (i + 1) * rStep;
        glm::vec3 innerCur (r1 * glm::cos(currentTheta), y, r1 * glm::sin(currentTheta));
        glm::vec3 innerNext(r1 * glm::cos(nextTheta),    y, r1 * glm::sin(nextTheta));
        glm::vec3 outerCur (r2 * glm::cos(currentTheta), y, r2 * glm::sin(currentTheta));
        glm::vec3 outerNext(r2 * glm::cos(nextTheta),    y, r2 * glm::sin(nextTheta));

        if (facingUp) makeTile(innerNext, innerCur, outerNext, outerCur, n, n, n, n,
                     capUV(innerNext), capUV(innerCur), capUV(outerNext), capUV(outerCur));
        else          makeTile(innerCur, innerNext, outerCur, outerNext, n, n, n, n,
                     capUV(innerCur), capUV(innerNext), capUV(outerCur), capUV(outerNext));
    }
}

//Cube

// one flat normal for the whole tile
void Cube::makeFlatTile(glm::vec3 tl, glm::vec3 tr, glm::vec3 bl, glm::vec3 br,
                        glm::vec2 uvTL, glm::vec2 uvTR, glm::vec2 uvBL, glm::vec2 uvBR) {
    glm::vec3 n = glm::normalize(glm::cross(bl - tl, br - tl));
    makeTile(tl, tr, bl, br, n, n, n, n, uvTL, uvTR, uvBL, uvBR);
}

void Cube::makeFace(glm::vec3 tl, glm::vec3 tr, glm::vec3 bl, glm::vec3 br) {
    int n = m_param1;
    glm::vec3 right = (tr - tl) / float(n);
    glm::vec3 down  = (bl - tl) / float(n);

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            glm::vec3 a = tl + float(j) * right + float(i) * down;
            // u: left -> right, v: bottom -> top
            float u0 = float(j) / n,        u1 = float(j + 1) / n;
            float v0 = 1.f - float(i) / n,  v1 = 1.f - float(i + 1) / n;
            makeFlatTile(a, a + right, a + down, a + right + down,
                         {u0, v0}, {u1, v0}, {u0, v1}, {u1, v1});
        }
    }
}

void Cube::setVertexData() {
    //front +z
    makeFace(glm::vec3(-0.5f,  0.5f,  0.5f), glm::vec3( 0.5f,  0.5f,  0.5f),
             glm::vec3(-0.5f, -0.5f,  0.5f), glm::vec3( 0.5f, -0.5f,  0.5f));
    //back -z
    makeFace(glm::vec3( 0.5f,  0.5f, -0.5f), glm::vec3(-0.5f,  0.5f, -0.5f),
             glm::vec3( 0.5f, -0.5f, -0.5f), glm::vec3(-0.5f, -0.5f, -0.5f));
    //right +x
    makeFace(glm::vec3( 0.5f,  0.5f,  0.5f), glm::vec3( 0.5f,  0.5f, -0.5f),
             glm::vec3( 0.5f, -0.5f,  0.5f), glm::vec3( 0.5f, -0.5f, -0.5f));
    //left -x
    makeFace(glm::vec3(-0.5f,  0.5f, -0.5f), glm::vec3(-0.5f,  0.5f,  0.5f),
             glm::vec3(-0.5f, -0.5f, -0.5f), glm::vec3(-0.5f, -0.5f,  0.5f));
    // top +y
    makeFace(glm::vec3(-0.5f,  0.5f, -0.5f), glm::vec3( 0.5f,  0.5f, -0.5f),
             glm::vec3(-0.5f,  0.5f,  0.5f), glm::vec3( 0.5f,  0.5f,  0.5f));
    // bottom -y
    makeFace(glm::vec3(-0.5f, -0.5f,  0.5f), glm::vec3( 0.5f, -0.5f,  0.5f),
             glm::vec3(-0.5f, -0.5f, -0.5f), glm::vec3( 0.5f, -0.5f, -0.5f));
}

//Sphere

void Sphere::makeWedge(float currentTheta, float nextTheta) {
    float phiStep = glm::radians(180.f / m_param1);

    auto point = [&](float phi, float theta) {
        return glm::vec3( m_radius * glm::sin(phi) * glm::cos(theta),
                         m_radius * glm::cos(phi),
                         -m_radius * glm::sin(phi) * glm::sin(theta));
    };
    auto uvAt = [&](float phi, float theta) {
        return glm::vec2(theta / TWO_PI, 1.f - phi / PI);
    };
    for (int i = 0; i < m_param1; i++) {
        float phi1 = i * phiStep;
        float phi2 = (i + 1) * phiStep;
        glm::vec3 tl = point(phi1, currentTheta), tr = point(phi1, nextTheta);
        glm::vec3 bl = point(phi2, currentTheta), br = point(phi2, nextTheta);
        // sphere normal = direction from center
        makeTile(tl, tr, bl, br,
                 glm::normalize(tl), glm::normalize(tr),
                 glm::normalize(bl), glm::normalize(br),
                 uvAt(phi1, currentTheta), uvAt(phi1, nextTheta),
                 uvAt(phi2, currentTheta), uvAt(phi2, nextTheta));
    }
}

void Sphere::setVertexData() {
    float thetaStep = glm::radians(360.f / m_param2);
    for (int i = 0; i < m_param2; i++) {
        makeWedge(i * thetaStep, (i + 1) * thetaStep);
    }
}

//Cone

glm::vec3 Cone::calcNorm(glm::vec3 pt) {
    return glm::normalize(glm::vec3(2.f * pt.x,
                                    -0.25f * (2.f * pt.y - 1.f),
                                    2.f * pt.z));
}

void Cone::makeSlopeSlice(float currentTheta, float nextTheta) {
    // t = 0 at the tip, t = 1 at the base edge
    auto point = [&](float t, float theta) {
        float r = m_radius * t;
        return glm::vec3(r * glm::cos(theta), 0.5f - t, r * glm::sin(theta));
    };

    // tip normal points toward the middle of this wedge
    float midTheta = (currentTheta + nextTheta) / 2.f;
    glm::vec3 tipNormal = glm::normalize(glm::vec3(glm::cos(midTheta), 0.5f, glm::sin(midTheta)));
    auto uvAt = [&](glm::vec3 p, float theta) {
        return glm::vec2(sideU(theta), p.y + 0.5f);
    };

    float tStep = 1.f / m_param1;
    for (int i = 0; i < m_param1; i++) {
        float t1 = i * tStep;
        float t2 = (i + 1) * tStep;
        glm::vec3 tl = point(t1, nextTheta), tr = point(t1, currentTheta);
        glm::vec3 bl = point(t2, nextTheta), br = point(t2, currentTheta);

        glm::vec3 nTL = (i == 0) ? tipNormal : calcNorm(tl);
        glm::vec3 nTR = (i == 0) ? tipNormal : calcNorm(tr);
        makeTile(tl, tr, bl, br, nTL, nTR, calcNorm(bl), calcNorm(br),
                 uvAt(tl, nextTheta), uvAt(tr, currentTheta),
                 uvAt(bl, nextTheta), uvAt(br, currentTheta));
    }
}

void Cone::setVertexData() {
    float thetaStep = glm::radians(360.f / m_param2);
    for (int i = 0; i < m_param2; i++) {
        float cur = i * thetaStep, next = (i + 1) * thetaStep;
        makeCapSlice(-0.5f, false, cur, next);   // bottom cap (base class)
        makeSlopeSlice(cur, next);               // side
    }
}

//Cylinder

void Cylinder::makeSideSlice(float currentTheta, float nextTheta) {
    // side normal = (cos θ, 0, sin θ), points straight out
    glm::vec3 nCur (glm::cos(currentTheta), 0.f, glm::sin(currentTheta));
    glm::vec3 nNext(glm::cos(nextTheta),    0.f, glm::sin(nextTheta));

    float yStep = 1.f / m_param1;
    for (int i = 0; i < m_param1; i++) {
        float y1 = 0.5f - i * yStep;   // upper edge
        float y2 = y1 - yStep;         // lower edge

        glm::vec3 tl = m_radius * nNext + glm::vec3(0.f, y1, 0.f);
        glm::vec3 tr = m_radius * nCur  + glm::vec3(0.f, y1, 0.f);
        glm::vec3 bl = m_radius * nNext + glm::vec3(0.f, y2, 0.f);
        glm::vec3 br = m_radius * nCur  + glm::vec3(0.f, y2, 0.f);

        makeTile(tl, tr, bl, br, nNext, nCur, nNext, nCur,
                 {sideU(nextTheta), y1 + 0.5f}, {sideU(currentTheta), y1 + 0.5f},
                 {sideU(nextTheta), y2 + 0.5f}, {sideU(currentTheta), y2 + 0.5f});
    }
}

void Cylinder::setVertexData() {
    float thetaStep = glm::radians(360.f / m_param2);
    for (int i = 0; i < m_param2; i++) {
        float cur = i * thetaStep, next = (i + 1) * thetaStep;
        makeCapSlice( 0.5f, true,  cur, next);   // top cap
        makeCapSlice(-0.5f, false, cur, next);   // bottom cap
        makeSideSlice(cur, next);
    }
}