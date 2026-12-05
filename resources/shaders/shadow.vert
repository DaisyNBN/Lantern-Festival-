#version 330 core

// same slot as position in MeshBuffer
layout(location = 0) in vec3 objectPos;

uniform mat4 u_model;
uniform mat4 u_lightSpaceMatrix;

uniform bool useInstancing;
uniform mat4 instanceModels[250];

void main() {
    mat4 model = useInstancing ? instanceModels[gl_InstanceID] : u_model;
    gl_Position = u_lightSpaceMatrix * model * vec4(objectPos, 1.0);
}
