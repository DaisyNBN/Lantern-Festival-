// GUIDES: https://learnopengl.com/Advanced-Lighting/HDR
//         https://learnopengl.com/Advanced-Lighting/Bloom
#include "realtime.h"
#include "settings.h"

//make canvas = window's size (remake if resize)
void Realtime::makeFBO() {
    m_fboWidth  = size().width()  * m_devicePixelRatio;
    m_fboHeight = size().height() * m_devicePixelRatio;
    m_fbo.destroy();
    //m_fbo.create(m_fbo_width, m_fbo_height, GL_RGBA8, true); // 2 for 2 textures (0 for scene, 1 for bright parts)
    // float color buffer for HDR (not clamp); depth as a texture for fog + DoF (Ke)
    m_fbo.create(m_fboWidth, m_fboHeight, GL_RGBA16F, true, 2, true);
    //Bloom
    for (int i = 0; i < 2; i++) {
        m_pingpong[i].destroy();
        m_pingpong[i].create(m_fboWidth, m_fboHeight, GL_RGBA16F, false);
    }
    makeFogDofFBOs();   // Ke: fog + depth of field targets, same size
}

//Lab 11 paintTexture + Bloom
void Realtime::paintTexture(GLuint sceneTex, GLuint bloomTex) {
    m_textureShader.bind();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    m_textureShader.setInt("tex", 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, bloomTex);
    m_textureShader.setInt("bloomBlur", 1);

    m_textureShader.setInt("hdr", settings.hdr);
    m_textureShader.setInt("bloom", settings.bloom && bloomTex != 0);   // 0 = bloom already added (DoF)
    m_textureShader.setFloat("exposure", settings.exposure);

    m_fullscreenQuad.draw();

    // unbind both slots, and leave slot 0 active
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    m_textureShader.unbind();
}

//Bloom
GLuint Realtime::blurBrightParts(GLuint brightTex) {
    bool horizontal = true, first_iteration = true;
    const int amount = 20; //adjust this to speard glow further

    m_blurShader.bind();
    glActiveTexture(GL_TEXTURE0);
    m_blurShader.setInt("image", 0);

    for (int i = 0; i < amount; i++) {
        m_pingpong[horizontal].bind();
        m_blurShader.setInt("horizontal", horizontal);
        // first pass reads the bright image, then the other ping-pong texture
        glBindTexture(GL_TEXTURE_2D, first_iteration ? brightTex
                                                     : m_pingpong[!horizontal].texture());
        m_fullscreenQuad.draw();
        horizontal = !horizontal;
        if (first_iteration) first_iteration = false;
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    m_blurShader.unbind();
    return m_pingpong[!horizontal].texture();   // the last one written
}