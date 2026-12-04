// GUIDES: https://learnopengl.com/Advanced-Lighting/HDR
//         https://learnopengl.com/Advanced-Lighting/Bloom
#include "realtime.h"
#include "settings.h"

//make canvas = window's size (remake if resize)
void Realtime::makeFBO() {
    m_fbo_width  = size().width()  * m_devicePixelRatio;
    m_fbo_height = size().height() * m_devicePixelRatio;
    m_fbo.destroy();
    //m_fbo.create(m_fbo_width, m_fbo_height, GL_RGBA8, true); // 2 for 2 textures (0 for scene, 1 for bright parts)
    m_fbo.create(m_fbo_width, m_fbo_height, GL_RGBA16F, true,2);   // float color buffer for HDR (not clamp)
    //Bloom
    for (int i = 0; i < 2; i++) {
        m_pingpong[i].destroy();
        m_pingpong[i].create(m_fbo_width, m_fbo_height, GL_RGBA16F, false);
    }
}

//Lab 11 paintTexture + Bloom
void Realtime::paintTexture(GLuint sceneTex, GLuint bloomTex) {
    glUseProgram(m_texture_shader);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    glUniform1i(glGetUniformLocation(m_texture_shader, "tex"), 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, bloomTex);
    glUniform1i(glGetUniformLocation(m_texture_shader, "bloomBlur"), 1);

    glUniform1i(glGetUniformLocation(m_texture_shader, "hdr"), settings.hdr);
    glUniform1i(glGetUniformLocation(m_texture_shader, "bloom"), settings.bloom);
    glUniform1f(glGetUniformLocation(m_texture_shader, "exposure"), settings.exposure);

    m_fullscreen_quad.draw();

    // unbind both slots, and leave slot 0 active
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}

//Bloom
GLuint Realtime::blurBrightParts() {
    bool horizontal = true, first_iteration = true;
    const int amount = 20; //adjust this to speard glow further

    glUseProgram(m_blur_shader);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(m_blur_shader, "image"), 0);

    for (int i = 0; i < amount; i++) {
        m_pingpong[horizontal].bind();
        glUniform1i(glGetUniformLocation(m_blur_shader, "horizontal"), horizontal);
        // first pass reads the bright image, then the other ping-pong texture
        glBindTexture(GL_TEXTURE_2D, first_iteration ? m_fbo.texture(1)
                                                     : m_pingpong[!horizontal].texture());
        m_fullscreen_quad.draw();
        horizontal = !horizontal;
        if (first_iteration) first_iteration = false;
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    return m_pingpong[!horizontal].texture();   // the last one written
}