#version 330 core

// same slot as position in MeshBuffer
layout(location = 0) in vec3 objectPos;

uniform mat4 u_model;
uniform mat4 u_lightSpaceMatrix;

void main() {
    gl_Position = u_lightSpaceMatrix * u_model * vec4(objectPos, 1.0);
}