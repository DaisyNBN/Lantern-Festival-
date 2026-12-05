#version 330 core

#define MAX_LIGHTS 8
#define LIGHT_DIRECTIONAL 0
#define LIGHT_POINT 1
#define LIGHT_SPOT 2

struct Light {
    int type;
    vec3 color;
    vec3 pos;
    vec3 dir;
    vec3 function;
    float angle;
    float penumbra;
};

in vec3 worldPos;
in vec3 worldNormal;
in vec2 uv;

//GUIDE: https://learnopengl.com/Advanced-Lighting/Bloom
layout(location = 0) out vec4 fragColor;     //GUIDE FragColor  -> attachment 0
layout(location = 1) out vec4 brightColor;   //GUIDE  BrightColor -> attachment 1

uniform float ka;
uniform float kd;
uniform float ks;

uniform vec3 cAmbient;
uniform vec3 cDiffuse;
uniform vec3 cSpecular;
uniform float shininess;

uniform vec3 camPos;

// texture (extra credit)
uniform bool useTexture;     // false -> normal Phong, no texture
uniform sampler2D tex;       // which texture unit to read from
uniform vec2 repeatUV;       // (repeatU, repeatV)
uniform float blend;

uniform int numLights;
uniform Light lights[MAX_LIGHTS];

// shadows
uniform sampler2D u_shadowMap;
uniform mat4  u_lightSpaceMatrix;
uniform bool  u_shadowsEnabled;
// which light is the moon
uniform int   u_shadowLightIndex;
uniform float u_shadowBias;
// 0 = hard, 1+ = soft
uniform int   u_pcfRadius;
// spacing between PCF samples
uniform float u_pcfStep;

//1.0 = lit AND 0.0 = in shadow
float computeShadow(vec3 P, vec3 N, vec3 L) {
    if (!u_shadowsEnabled) return 1.0;

    // where this point lands in the moon's picture
    vec4 lightClip = u_lightSpaceMatrix * vec4(P, 1.0);
    vec3 p = lightClip.xyz / lightClip.w * 0.5 + 0.5;
    if (p.z > 1.0) return 1.0;

    // tilted surfaces need a bit more bias
    float bias = max(u_shadowBias * (1.0 - dot(N, L)), u_shadowBias * 0.1);

    // check a grid of nearby texels and average
    float lit = 0.0;
    int samples = 0;
    for (int x = -u_pcfRadius; x <= u_pcfRadius; ++x) {
        for (int y = -u_pcfRadius; y <= u_pcfRadius; ++y) {
            float closest = texture(u_shadowMap, p.xy + vec2(x,y) * u_pcfStep).r;
            lit += (p.z - bias > closest) ? 0.0 : 1.0;
            samples++;
        }
    }
    return lit / float(samples);
}

float attenuation(Light light, float d) {
    vec3 f = light.function;
    return min(1.0, 1.0 / (f.x + f.y * d + f.z * d * d));
}

float spotFalloff(Light light, vec3 dirFromLight) {
    float x = acos(clamp(dot(normalize(dirFromLight), normalize(light.dir)), -1.0, 1.0));
    float outer = light.angle;
    float inner = light.angle - light.penumbra;
    if (x <= inner) {
        return 1.0;
    }
    if (x > outer) {
        return 0.0;
    }
    float s = (x - inner) / (outer - inner);
    float falloff = -2.0 * s * s * s + 3.0 * s * s;
    return 1.0 - falloff;
}

void main() {
    vec3 N = normalize(worldNormal);
    vec3 V = normalize(camPos - worldPos);

    // diffuse color
    vec3 diffuseColor = kd * cDiffuse;
    vec3 texColor = vec3(1.0);                               //WISH TEXTURE: texture declare outside the if

    if (useTexture) {
        texColor = texture(tex, uv * repeatUV).rgb;        //WISH TEXTURE no need to declare here
        diffuseColor = mix(diffuseColor, texColor, blend); // (1-blend)*a + blend*b
    }

    vec3 color = ka * cAmbient;
    if (useTexture) color *= mix(vec3(1.0), texColor, blend);   //WISH TEXTURE tints the glow

    for (int i = 0; i < numLights; i++) {
        Light light = lights[i];

        vec3 L;
        float intensity = 1.0;
        if (light.type == LIGHT_DIRECTIONAL) {
            L = -normalize(light.dir);
        } else {
            vec3 toLight = light.pos - worldPos;
            float d = length(toLight);
            L = toLight / d;
            intensity = attenuation(light, d);
            if (light.type == LIGHT_SPOT) {
                intensity *= spotFalloff(light, -L);
            }
        }
        if (intensity <= 0.0) {
            continue;
        }

        vec3 lightColor = intensity * light.color;

        //only the moon casts shadows
        if (i == u_shadowLightIndex) {
            lightColor *= computeShadow(worldPos, N, L);
        }

        float NdotL = dot(N, L);
        if (NdotL > 0.0) {
            color += lightColor * diffuseColor * NdotL;
        }

        vec3 R = 2.0 * dot(N, L) * N - L;
        float RdotV = dot(R, V);
        if (RdotV > 0.0) {
            float specPow = (shininess > 0.0) ? pow(RdotV, shininess) : 1.0;
            color += lightColor * ks * cSpecular * specPow;
        }
    }

    fragColor = vec4(color, 1.0);    // no clamp for HDR

    //GUIDE check whether fragment output is higher than threshold
    //if so output as brightness color
    float brightness = dot(fragColor.rgb, vec3(0.2126, 0.7152, 0.0722));
    if (brightness > 1.0)
        brightColor = vec4(fragColor.rgb, 1.0);
    else
        brightColor = vec4(0.0, 0.0, 0.0, 1.0);
}