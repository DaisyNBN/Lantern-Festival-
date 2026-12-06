#include "fbo.h"
#include <vector>
#include <iostream>
//GUIDE: https://learnopengl.com/Advanced-Lighting/Bloom
void FBO::create(int width, int height, GLenum colorFormat, bool withDepth, int numColors,
                 bool depthAsTexture) {
    m_width = width;
    m_height = height;

    GLint prevFBO;                                    // remember current FBO
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFBO);

    // color texture (Lab 11 Task 19)
    //bloom 1 or 2 color textures (0 = scene, 1 = bright parts)
    for (int i = 0; i < numColors; i++) {
        glGenTextures(1, &m_textures[i]);
        glBindTexture(GL_TEXTURE_2D, m_textures[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, colorFormat, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    // FBO (Lab 11 Task 18) + color attachment (Task 21)
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    // Bloom texture i -> GL_COLOR_ATTACHMENT0 + i
    for (int i = 0; i < numColors; i++) {
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, m_textures[i], 0);
    }
    //GUIDE draw into all color attachments
    GLenum attachments[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
    glDrawBuffers(numColors, attachments);

    // depth renderbuffer (Lab 11 Task 20 + 21) only needed for 3D drawing
    if (withDepth && depthAsTexture) {
        // depth as a texture so later passes (fog, depth of field) can sample it. nearest = no blending of depths
        glGenTextures(1, &m_depthTexture);
        glBindTexture(GL_TEXTURE_2D, m_depthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depthTexture, 0);
    } else if (withDepth) {
        glGenRenderbuffers(1, &m_renderbuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, m_renderbuffer);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_renderbuffer);
    }

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "FBO is not complete!" << std::endl;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, prevFBO);       // Lab 11 Task 22: unbind
}

void FBO::destroy() {
    if (m_renderbuffer) glDeleteRenderbuffers(1, &m_renderbuffer);
    if (m_depthTexture) glDeleteTextures(1, &m_depthTexture);
    m_depthTexture = 0;
    // Bloom: delete every color texture
    for (int i = 0; i < 2; i++) {
        if (m_textures[i]) glDeleteTextures(1, &m_textures[i]);
        m_textures[i] = 0;
    }
    if (m_fbo)          glDeleteFramebuffers(1, &m_fbo);
    m_fbo = m_renderbuffer = 0;
}


void FBO::bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_width, m_height);              //Lab 11 Task 28
}

//FullscreenQuad

void FullscreenQuad::init() {
    std::vector<GLfloat> data = {
        //  position        uv
        -1.f,  1.f, 0.f,   0.f, 1.f,
        -1.f, -1.f, 0.f,   0.f, 0.f,
        1.f, -1.f, 0.f,   1.f, 0.f,
        1.f,  1.f, 0.f,   1.f, 1.f,
        -1.f,  1.f, 0.f,   0.f, 1.f,
        1.f, -1.f, 0.f,   1.f, 0.f
    };
    glGenBuffers(1, &m_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(GLfloat), data.data(), GL_STATIC_DRAW);

    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), reinterpret_cast<void*>(3 * sizeof(GLfloat)));
    glBindVertexArray(0);                             // unbind AFTER attributes
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void FullscreenQuad::draw() const {
    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void FullscreenQuad::destroy() {
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);
}