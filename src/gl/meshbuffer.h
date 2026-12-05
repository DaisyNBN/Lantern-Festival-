#pragma once

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <vector>

class MeshBuffer
{
public:
    void create();
    void upload(const std::vector<float> &data);
    void draw() const;
    void drawInstanced(int count) const;    // draw 'count' copies in one call
    void destroy();

private:
    GLuint m_vbo = 0;
    GLuint m_vao = 0;
    GLsizei m_vertexCount = 0;
};