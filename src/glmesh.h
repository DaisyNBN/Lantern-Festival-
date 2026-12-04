#pragma once
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <vector>

class GLMesh {
public:
    void init();                                   // create VBO/VAO + attribute layout
    void upload(const std::vector<float> &data);   // send vertex data to GPU
    void draw() const;
    void destroy();
    void drawInstanced(int count) const;    // draw 'count' copies in one call

private:
    GLuint m_vbo = 0;
    GLuint m_vao = 0;
    GLsizei m_numVerts = 0;
};