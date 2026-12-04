#version 330 core

layout(location = 0) in vec3 objectPos;
layout(location = 1) in vec3 objectNormal;

out vec3 worldPos;
out vec3 worldNormal;
uniform mat4 modelMatrix;
uniform mat3 normalMatrix;
uniform mat4 viewMatrix;
uniform mat4 projMatrix;

void main() {
    vec4 world = modelMatrix * vec4(objectPos, 1.0);
    worldPos = world.xyz;
    worldNormal = normalMatrix * objectNormal;
    gl_Position = projMatrix * viewMatrix * world;
}