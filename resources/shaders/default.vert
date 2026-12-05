#version 330 core

layout(location = 0) in vec3 objectPos;
layout(location = 1) in vec3 objectNormal;
layout(location = 2) in vec2 objectUV;

out vec3 worldPos;
out vec3 worldNormal;
out vec2 uv;

uniform mat4 modelMatrix;
uniform mat3 normalMatrix;
uniform mat4 viewMatrix;
uniform mat4 projMatrix;

// Instancing method 1: uniform array + gl_InstanceID
uniform bool useInstancing;
uniform mat4 instanceModels[250];

void main() {
    mat4 model = useInstancing ? instanceModels[gl_InstanceID] : modelMatrix;
    mat3 nMat  = useInstancing ? transpose(inverse(mat3(model))) : normalMatrix;

    vec4 world = model * vec4(objectPos, 1.0);
    worldPos = world.xyz;
    worldNormal = nMat * objectNormal;
    uv = objectUV;
    gl_Position = projMatrix * viewMatrix * world;
}
