#include "texture.h"
#include <QImage>
#include <iostream>

GLuint loadTexture(const std::string &path) {
    QImage img(QString::fromStdString(path));
    if (img.isNull()) {
        std::cerr << "Failed to load texture " << path << std::endl;
        return 0;
    }

    img = img.convertToFormat(QImage::Format_RGBA8888).mirrored();

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img.width(), img.height(), 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, img.bits());
    glGenerateMipmap(GL_TEXTURE_2D);   // GPU builds the mip levels

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); // trilinear
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);               // bilinear
    glBindTexture(GL_TEXTURE_2D, 0);
    return id;
}