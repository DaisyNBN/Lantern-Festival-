#pragma once
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <string>

// Loads an image file into an OpenGL texture. Returns 0 if it fails
GLuint loadTexture(const std::string &path);