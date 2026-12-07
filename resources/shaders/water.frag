#version 330 core

in vec2 textureUV;
in vec3 worldPos;

uniform sampler2D water_texture;
uniform sampler2D water_height;

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec4 brightColor;

// settings uniforms
uniform bool useNormalMapping;
uniform bool useBumpMapping;
uniform float bumpStrength;
uniform bool useSimpleScroll;
uniform bool useComplexScroll;

// time uniform
uniform float complexScrollTime;
uniform float simpleScrollTime;

// lighting uniforms
// ambient
uniform float ka;
uniform vec3 cAmbient;

// diffuse
uniform float kd;
uniform vec3 cDiffuse;

// specular
uniform float ks;
uniform vec3 cSpecular;
uniform vec3 camPos;
uniform float shininess;

// lights struct
struct Light { // adapted from scenedata.h
    int type; // 0 for point, 1 for directional, 2 for spot
    vec3 color;
    vec3 function; // Attenuation function
    vec3 pos; // Position with CTM applied (Not applicable to directional lights)
    vec3 dir; // Direction with CTM applied (Not applicable to point lights)
    float penumbra; // Only applicable to spot lights, in RADIANS
    float angle;    // Only applicable to spot lights, in RADIANS
    float width, height; // No longer supported (area lights)
};

uniform int numLights;
uniform Light lights[8];

uniform sampler2D u_shadowMap;
uniform mat4 u_lightSpaceMatrix;
uniform bool u_shadowsEnabled;
uniform int u_shadowLightIndex;
uniform float u_shadowBias;
uniform int u_pcfRadius;
uniform float u_pcfStep;

const int LIGHT_DIRECTIONAL = 0;
const int LIGHT_POINT = 1;
const int LIGHT_SPOT = 2;

float computeShadow(vec3 P, vec3 N, vec3 L) {
    if (!u_shadowsEnabled) return 1.0;

    vec4 lightClip = u_lightSpaceMatrix * vec4(P, 1.0);
    vec3 p = lightClip.xyz / lightClip.w * 0.5 + 0.5;
    if (p.z > 1.0) return 1.0;

    float bias = max(u_shadowBias * (1.0 - dot(N, L)), u_shadowBias * 0.1);
    float lit = 0.0;
    int samples = 0;
    for (int x = -u_pcfRadius; x <= u_pcfRadius; ++x) {
        for (int y = -u_pcfRadius; y <= u_pcfRadius; ++y) {
            float closest = texture(u_shadowMap, p.xy + vec2(x, y) * u_pcfStep).r;
            lit += (p.z - bias > closest) ? 0.0 : 1.0;
            samples++;
        }
    }
    return lit / float(samples);
}

// adapted computeAttAndLightDir() from lightmodel.cpp
void computeAttAndLightDir(Light light, vec3 intersect_pt_w, out float att, out vec3 pt_to_light) {
    att = 0.0;
    pt_to_light = vec3(0.0);

    if (light.type == LIGHT_POINT) {
        // compute attenuation factor
        float distance = length(light.pos - intersect_pt_w);
        float c1 = light.function[0];
        float c2 = light.function[1];
        float c3 = light.function[2];
        att = min(1.0, 1.0 / (c1 + distance * c2 + distance * distance * c3));

        // construct vector from surface to light
        pt_to_light = normalize(light.pos - intersect_pt_w); // points from surface to light source

    } else if (light.type == LIGHT_DIRECTIONAL) {
        // compute attenuation factor
        att = 1.0;

        // construct vector from surface to light
        pt_to_light = -normalize(light.dir);

    } else if (light.type == LIGHT_SPOT) {
        // compute attenuation factor (same as point light)
        float distance = length(light.pos - intersect_pt_w);
        float c1 = light.function[0];
        float c2 = light.function[1];
        float c3 = light.function[2];
        float distance_att = min(1.0, 1.0 / (c1 + distance * c2 + distance * distance * c3)); // will need to multiply this with falloff to get total att

        // construct vector from surface to light
        pt_to_light = normalize(light.pos - intersect_pt_w); // points from surface to light source

        // compute falloff
        vec3 spot_dir = normalize(light.dir);
        float cos_theta = clamp(dot(spot_dir, -pt_to_light), -1.0, 1.0);
        float x = acos(cos_theta);

        float theta_outer = light.angle;
        float theta_inner = theta_outer - light.penumbra;
        float falloff;

        if (x >= theta_outer) { // outside of cone
            falloff = 1.0;
        } else if (x <= theta_inner) { // inside inner cone
            falloff = 0.0;
        } else { // in between outer and inner cones
            float t = (x - theta_inner) / (theta_outer - theta_inner);
            falloff = -2.0 * t * t * t + 3.0 * t * t;
        }

        // multiply to distance attenuation to compute total attenuation
        att = distance_att * (1.0 - falloff);
    }
}

// helpers for scrolling texture
vec2 animatedUV(vec2 baseUV) {
    baseUV -= vec2(0.02, 0.01) * simpleScrollTime;

    // read the original height
    float height = texture(water_height, baseUV).r;

    // displace higher areas more for more realistic waves?
    float amplitude = mix(0.006, 0.03, height);

    // oscillate along some designated direction
    vec2 direction = normalize(vec2(1.0, -1.0)); // hardcoded
    vec2 wobble = direction * sin(0.8 * complexScrollTime);

    vec2 drift = vec2(0.006, 0.003) * complexScrollTime;
    return baseUV - drift + amplitude * wobble;
}

float animatedHeight(vec2 baseUV) {
    return texture(water_height, animatedUV(baseUV)).r;
}

void main() {
    // adapted getPhongColor() from lightmodel.cpp

    vec2 baseUV = textureUV * 4.0; // default uv
    vec2 uv = animatedUV(baseUV);

    // transform tangent normal into world space normal
    vec3 T = vec3(1.0, 0.0,  0.0); // increasing U
    vec3 B = vec3(0.0, 0.0, -1.0); // increasing V
    vec3 N = vec3(0.0, 1.0,  0.0); // surface normal
    mat3 TBN = mat3(T, B, N); // matrix that converts from tangent space to world space

    vec3 normal_w = N; // default (no special mapping)

    if (useNormalMapping) {
        // convert color in texture to tangent normal
        vec3 stored_color = texture(water_texture, uv).rgb;
        vec3 decoded_normal = stored_color * 2.0 - 1.0;
        vec3 normal_tangent = normalize(decoded_normal);

        // account for complex scroll distortion of tangent
        if (complexScrollTime > 0.0) {
            vec2 texel = 1.0 / vec2(textureSize(water_height, 0));

            // measure how the animated texture coordinates change when moving along the original U and V directions
            vec2 dU = (animatedUV(baseUV + vec2(texel.x, 0.0)) - animatedUV(baseUV - vec2(texel.x, 0.0))) / (2.0 * texel.x);

            vec2 dV = (animatedUV(baseUV + vec2(0.0, texel.y)) - animatedUV(baseUV - vec2(0.0, texel.y))) / (2.0 * texel.y);

            // adjust the normal's tilt
            normal_tangent = normalize(vec3(
                dot(dU, normal_tangent.xy),
                dot(dV, normal_tangent.xy),
                normal_tangent.z
            ));
        }

        normal_w = normalize(TBN * normal_tangent);
    } else if (useBumpMapping) {
        // convert one pixel to uv offset in height map
        vec2 texel = 1.0 / vec2(textureSize(water_height, 0));

        // sample heights around texel (red channel contains heights)
        float left = animatedHeight(baseUV - vec2(texel.x, 0.0));
        float right = animatedHeight(baseUV + vec2(texel.x, 0.0));
        float down = animatedHeight(baseUV - vec2(0.0, texel.y));
        float up = animatedHeight(baseUV + vec2(0.0, texel.y));

        // estimate height derivatives
        float slopeU = (right - left) / (2.0 * texel.x);
        float slopeV = (up - down) / (2.0 * texel.y);

        // construct normal perpendicular to height surface
        vec3 normal_tangent = normalize(vec3(-bumpStrength * slopeU, -bumpStrength * slopeV, 1.0));

        normal_w = normalize(TBN * normal_tangent);   
    }

    // EVERYTHING BELOW HERE IS TAKEN STRAIGHT FROM DEFAULT.FRAG
    // vec3 normal_w = normalize(worldNormal);
    vec3 dir_to_origin = normalize(camPos - worldPos);
    vec3 intersect_pt_w = worldPos;

    vec3 illumination = vec3(0.0);

    // ambient
    illumination += ka * cAmbient;

    // DIFFUSE, SPECULAR
    for (int i = 0; i < numLights; i++) {
        Light light = lights[i];

        // compute attenuation factor and vector from intersection pt to light for each type of light
        float att;
        vec3 pt_to_light;
        computeAttAndLightDir(light, intersect_pt_w, att, pt_to_light);

        vec3 light_color = att * light.color;
        if (i == u_shadowLightIndex) {
            light_color *= computeShadow(intersect_pt_w, normal_w, pt_to_light);
        }

        // DIFFUSE
        vec3 diffuse_color = kd * cDiffuse;
        float n_dot_l = max(0.0, dot(normal_w, pt_to_light)); // positive if surface is facing light source, else 0

        illumination += light_color * diffuse_color * n_dot_l;

        // SPECULAR
        if (n_dot_l > 0.0) {
            vec3 reflected_light = 2.0 * dot(pt_to_light, normal_w) * normal_w - pt_to_light; // unit vector that reflects light ray across surface normal
            float rl_dot_origin = max(0.0, dot(dir_to_origin, reflected_light)); // measures how aligned the reflected ray is with direction to ray origin (for initial ray, it points to camera)

            float specular_factor = 1.0; // set default value for when shininess = 0
            if (shininess > 0.0) {
                specular_factor = pow(rl_dot_origin, shininess);
            }

            vec3 spec_color = ks * cSpecular * specular_factor;
            illumination += light_color * spec_color;
        }
    }

    fragColor = vec4(illumination, 1.0);
    float brightness = dot(fragColor.rgb, vec3(0.2126, 0.7152, 0.0722));
    brightColor = brightness > 1.0 ? vec4(fragColor.rgb, 1.0) : vec4(0.0, 0.0, 0.0, 1.0);
}