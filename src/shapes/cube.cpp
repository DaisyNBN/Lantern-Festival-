#include "cube.h"

void Cube::makeFace(glm::vec3 topLeft, glm::vec3 topRight,
                    glm::vec3 bottomLeft, glm::vec3 bottomRight) {
    int n = m_param1;
    glm::vec3 right = (topRight - topLeft)/float(n);
    glm::vec3 down  = (bottomLeft - topLeft)/float(n);
    glm::vec3 normal = glm::normalize(glm::cross(bottomLeft - topLeft, bottomRight - topLeft));

    for (int row = 0; row < n; row++) {
        for (int col = 0; col < n; col++) {
            glm::vec3 tl = topLeft + float(col) * right + float(row) * down;
            glm::vec3 tr = tl + right;
            glm::vec3 bl = tl + down;
            glm::vec3 br = tl + right + down;
            makeTile(tl, tr, bl, br, normal, normal, normal, normal);
        }
    }
}

void Cube::setVertexData() {
    //+z face
    makeFace(glm::vec3(-0.5f,  0.5f,  0.5f),
             glm::vec3( 0.5f,  0.5f,  0.5f),
             glm::vec3(-0.5f, -0.5f,  0.5f),
             glm::vec3( 0.5f, -0.5f,  0.5f));
    //-z face
    makeFace(glm::vec3( 0.5f,  0.5f, -0.5f),
             glm::vec3(-0.5f,  0.5f, -0.5f),
             glm::vec3( 0.5f, -0.5f, -0.5f),
             glm::vec3(-0.5f, -0.5f, -0.5f));
    //+x face
    makeFace(glm::vec3( 0.5f,  0.5f,  0.5f),
             glm::vec3( 0.5f,  0.5f, -0.5f),
             glm::vec3( 0.5f, -0.5f,  0.5f),
             glm::vec3( 0.5f, -0.5f, -0.5f));
    //-x face
    makeFace(glm::vec3(-0.5f,  0.5f, -0.5f),
             glm::vec3(-0.5f,  0.5f,  0.5f),
             glm::vec3(-0.5f, -0.5f, -0.5f),
             glm::vec3(-0.5f, -0.5f,  0.5f));
    //+y face
    makeFace(glm::vec3(-0.5f,  0.5f, -0.5f),
             glm::vec3( 0.5f,  0.5f, -0.5f),
             glm::vec3(-0.5f,  0.5f,  0.5f),
             glm::vec3( 0.5f,  0.5f,  0.5f));
    //-y face
    makeFace(glm::vec3(-0.5f, -0.5f,  0.5f),
             glm::vec3( 0.5f, -0.5f,  0.5f),
             glm::vec3(-0.5f, -0.5f, -0.5f),
             glm::vec3( 0.5f, -0.5f, -0.5f));
}