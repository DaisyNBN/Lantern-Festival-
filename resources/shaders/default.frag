#version 330 core

in vec3 worldPos;
in vec3 worldNormal;
in vec2 uv;
//out vec4 fragColor;
//GUIDE: https://learnopengl.com/Advanced-Lighting/Bloom
layout(location = 0) out vec4 fragColor;     //GUIDE FragColor  -> attachment 0
layout(location = 1) out vec4 brightColor;   //GUIDE  BrightColor -> attachment 1

//0 = point, 1 = directional, 2 = spot
struct Light {
    int type;
    vec3 color;
    vec3 pos;
    vec3 dir;
    vec3 atten;
    float angle;
    float penumbra;

};
uniform Light lights[8];
uniform int numLights;

// global coefficients
uniform float ka;
uniform float kd;
uniform float ks;

// material
uniform vec3 cAmbient;
uniform vec3 cDiffuse;
uniform vec3 cSpecular;
uniform float shininess;
// texture (extra credit)
uniform bool useTexture;     // false -> normal Phong, no texture
uniform sampler2D tex;       // which texture unit to read from
uniform vec2 repeatUV;       // (repeatU, repeatV)
uniform float blend;

uniform vec3 camPos;

float attenuation(Light l, float d) {
    return min(1.0, 1.0 / (l.atten.x + l.atten.y * d + l.atten.z * d * d));
}

float spotFalloff(Light l, vec3 lightToPoint) {
    float x = acos(clamp(dot(normalize(l.dir), lightToPoint), -1.0, 1.0)); // angle off center
    float outer = l.angle;
    float inner = l.angle - l.penumbra;
    if (x <= inner) return 1.0;
    if (x >= outer) return 0.0;
    float t = (x - inner) / (outer - inner);
    return 1.0 - (-2.0 * t * t * t + 3.0 * t * t);
}

void main() {
    vec3 N = normalize(worldNormal);
    vec3 V = normalize(camPos - worldPos);   // pixel -> camera
    // diffuse color
    vec3 diffuseColor = kd * cDiffuse;
    vec3 texColor = vec3(1.0);                               //WISH TEXTURE: texture declare outside the if

    if (useTexture) {
        texColor = texture(tex, uv * repeatUV).rgb;        //WISH TEXTURE no need to declare here
        diffuseColor = mix(diffuseColor, texColor, blend); // (1-blend)*a + blend*b
    }

    vec3 color = ka * cAmbient;              // ambient once
    if (useTexture) color *= mix(vec3(1.0), texColor, blend);   //WISH TEXTURE tints the glow


    for (int i = 0; i < numLights; i++) {
        Light l = lights[i];
        vec3 L;
        float intensity = 1.0;

        if (l.type == 1) {                   // directional
            L = normalize(-l.dir);
        } else {                             // point or spot
            vec3 toLight = l.pos - worldPos;
            float d = length(toLight);
            L = toLight / d;
            intensity = attenuation(l, d);
            if (l.type == 2) intensity *= spotFalloff(l, -L);
        }

        float NdotL = max(dot(N, L), 0.0);
        //vec3 diffuse = kd * cDiffuse * NdotL;
        vec3 diffuse = diffuseColor * NdotL;

        vec3 R = 2.0 * dot(N, L) * N - L;
        float RdotV = max(dot(R, V), 0.0);
        float specPow = 0.0;
        if (RdotV > 0.0) {
            specPow = (shininess > 0.0) ? pow(RdotV, shininess) : 1.0;
        }
        vec3 specular = ks * cSpecular * specPow;

        color += intensity * l.color * (diffuse + specular);
    }

    //fragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
    fragColor = vec4(color, 1.0);    // no clamp for HDR

    //GUIDE check whether fragment output is higher than threshold
    //if so output as brightness color
    float brightness = dot(fragColor.rgb, vec3(0.2126, 0.7152, 0.0722));
    if (brightness > 1.0)
        brightColor = vec4(fragColor.rgb, 1.0);
    else
        brightColor = vec4(0.0, 0.0, 0.0, 1.0);
}