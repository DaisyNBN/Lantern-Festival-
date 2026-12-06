#pragma once
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>

//color texture + optional depth (Lab 11 makeFBO)
class FBO {
public:
    // numColors = 1 (normal), 2 (bloom)
    // depthAsTexture: store depth in a texture (not a renderbuffer) so fog / DoF shaders can read it
    void create(int width, int height, GLenum colorFormat, bool withDepth, int numColors = 1,
                bool depthAsTexture = false);
    void destroy();
    void bind() const;
    GLuint texture(int i = 0) const { return m_textures[i]; }
    GLuint depthTexture() const { return m_depthTexture; }   // 0 unless depthAsTexture

private:
    GLuint m_fbo = 0;
    GLuint m_textures[2] = {0, 0}; //now have 2 color textures for Bloom
    GLuint m_renderbuffer = 0;
    GLuint m_depthTexture = 0;
    int m_width = 0, m_height = 0;
};

// two triangles covering the screen, with uv (Lab 11)
class FullscreenQuad {
public:
    void init();
    void draw() const;
    void destroy();

private:
    GLuint m_vbo = 0, m_vao = 0;
};