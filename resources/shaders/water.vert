#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;

uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;

out vec2 textureUV;
out vec3 worldPos;

void main() {
     // OUT: transform vertex position from obj to world space (water has no obj space though, so just itself)
    worldPos = position;

    // OUT: uv coords
    textureUV = uv;

    gl_Position = projectionMatrix * viewMatrix * vec4(position, 1.0);
}