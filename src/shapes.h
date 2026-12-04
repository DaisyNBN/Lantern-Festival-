#pragma once
#include <vector>
#include <algorithm>
#include <glm/glm.hpp>

// Vertex layout [px py pz nx ny nz] per vertex
class Shape {
public:
    virtual ~Shape() = default;

    void updateParams(int param1, int param2) {
        m_param1 = std::max(param1, minParam1());   // clamp so shape never disappears
        m_param2 = std::max(param2, minParam2());
        m_vertexData.clear();
        setVertexData();
    }
    const std::vector<float>& getVertexData() const { return m_vertexData; }

protected:
    virtual void setVertexData() = 0;           // each shape builds its own triangles
    virtual int minParam1() const { return 1; }
    virtual int minParam2() const { return 3; }

    void insertVec3(glm::vec3 v);
    void insertVec2(glm::vec2 v);
    void makeTile(glm::vec3 tl, glm::vec3 tr, glm::vec3 bl, glm::vec3 br,
                  glm::vec3 nTL, glm::vec3 nTR, glm::vec3 nBL, glm::vec3 nBR,
                  glm::vec2 uvTL, glm::vec2 uvTR, glm::vec2 uvBL, glm::vec2 uvBR);
    void makeCapSlice(float y, bool facingUp, float currentTheta, float nextTheta); // cone + cylinder

    std::vector<float> m_vertexData;
    int m_param1 = 1;
    int m_param2 = 3;
    float m_radius = 0.5f;
};

//Cube
class Cube : public Shape {
protected:
    void setVertexData() override;
    int minParam2() const override { return 1; }   // cube ignores param2
private:
    void makeFlatTile(glm::vec3 tl, glm::vec3 tr, glm::vec3 bl, glm::vec3 br,
                      glm::vec2 uvTL, glm::vec2 uvTR, glm::vec2 uvBL, glm::vec2 uvBR);
    void makeFace(glm::vec3 tl, glm::vec3 tr, glm::vec3 bl, glm::vec3 br);
};

// Sphere
class Sphere : public Shape {
protected:
    void setVertexData() override;
    int minParam1() const override { return 2; }   // 1 would be flat
private:
    void makeWedge(float currentTheta, float nextTheta);
};

//Cone
class Cone : public Shape {
protected:
    void setVertexData() override;
private:
    void makeSlopeSlice(float currentTheta, float nextTheta);
    glm::vec3 calcNorm(glm::vec3 pt);
};

//Cylinder
class Cylinder : public Shape {
protected:
    void setVertexData() override;
private:
    void makeSideSlice(float currentTheta, float nextTheta);
};