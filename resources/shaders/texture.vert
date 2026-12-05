#version 330 core

layout(location = 0) in vec3 position;   // quad corner (-1..1)
layout(location = 1) in vec2 uvIn;       // texture coordinate (0..1)

out vec2 uv;

void main() {
    uv = uvIn;
    gl_Position = vec4(position, 1.0);   // already in screen space, no matrices
}