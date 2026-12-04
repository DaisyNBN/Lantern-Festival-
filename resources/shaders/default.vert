#version 330 core

layout(location = 0) in vec3 objectPos;
layout(location = 1) in vec3 objectNormal;
layout(location = 2) in vec2 objectUV;

out vec3 worldPos;
out vec3 worldNormal;
out vec2 uv;

uniform mat4 modelMatrix;
uniform mat3 normalMatrix;   // inverse-transpose, computed on CPU
uniform mat4 viewMatrix;
uniform mat4 projMatrix;

// Instancing method 1: uniform array + gl_InstanceID
uniform bool useInstancing;
uniform mat4 instanceModels[250];     // = LanternField::MAX_LANTERNS


void main() {
    mat4 model = useInstancing ? instanceModels[gl_InstanceID] : modelMatrix;
    mat3 nMat  = useInstancing ? transpose(inverse(mat3(model))) : normalMatrix;

    vec4 wp = model * vec4(objectPos, 1.0);
    worldPos = wp.xyz;
    worldNormal = normalize(nMat * objectNormal);
    uv = objectUV;
    gl_Position = projMatrix * viewMatrix * wp;
}