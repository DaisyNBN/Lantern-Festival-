#version 330 core
// Screen-space fog (Ke). Runs on the HDR scene before bloom + tone mapping.
// Reads the scene color, the bloom "bright" texture and the depth texture,
// and writes fogged versions of both so lanterns deep in the fog also glow less.
in vec2 uv;

layout(location = 0) out vec4 fragColor;    // fogged scene color
layout(location = 1) out vec4 brightColor;  // fogged bright parts (bloom input)

uniform sampler2D colorTex;   // scene color (HDR)
uniform sampler2D brightTex;  // bright parts from default.frag
uniform sampler2D depthTex;   // scene depth, in [0, 1]

uniform float nearPlane;
uniform float farPlane;
uniform mat4 invProj;  // inverse of the camera projection matrix
uniform bool showDepth;

// Fog
const int FOG_LINEAR = 0;
const int FOG_EXP    = 1;
const int FOG_EXP2   = 2;
uniform bool fogEnabled;
uniform int fogMode;
uniform float fogDensity; // used by EXP / EXP2
uniform float fogStart;  // used by LINEAR
uniform float fogEnd;   // used by LINEAR
uniform vec3 fogColor;

// Converts a nonlinear depth-buffer value in [0, 1] into the positive
// eye-space distance along the view axis, in [nearPlane, farPlane].
float linearizeDepth(float d) {
    float zNdc = d * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane) /
           (farPlane + nearPlane - zNdc * (farPlane - nearPlane));
}

// Reconstructs this pixel's camera-space position from its depth value.
vec3 viewPosFromDepth(vec2 texCoord, float d) {
    vec4 ndc = vec4(texCoord * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    vec4 v = invProj * ndc;
    return v.xyz / v.w;
}

// Fraction of fog in [0, 1] (0 = clear, 1 = fully fogged) at a given distance.
float fogAmount(float dist) {
    if (fogMode == FOG_LINEAR) {
        if (fogEnd <= fogStart) return dist >= fogStart ? 1.0 : 0.0;
        return clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    }
    if (fogMode == FOG_EXP) {
        return 1.0 - exp(-fogDensity * dist);
    }
    float x = fogDensity * dist;   // FOG_EXP2
    return 1.0 - exp(-x * x);
}

void main() {
    float d = texture(depthTex, uv).r;

    if (showDepth) {
        float eyeDepth = linearizeDepth(d);
        // Near = black, far (and empty background) = white
        float v = clamp((eyeDepth - nearPlane) / (farPlane - nearPlane), 0.0, 1.0);
        fragColor = vec4(vec3(v), 1.0);
        brightColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    vec3 color = texture(colorTex, uv).rgb;
    vec3 bright = texture(brightTex, uv).rgb;

    if (fogEnabled) {
        // Empty background (nothing drawn) is treated as infinitely far away,
        // so the sky becomes the fog color and objects fade into it seamlessly.
        float f = 1.0;
        if (d < 1.0) {
            // Radial distance (not view-axis z) so fog doesn't change when the camera rotates in place.
            float dist = length(viewPosFromDepth(uv, d));
            f = fogAmount(dist);
        }
        color = mix(color, fogColor, f);
        bright *= (1.0 - f);   // a lantern hidden by fog shouldn't bloom through it
    }

    fragColor = vec4(color, 1.0);
    brightColor = vec4(bright, 1.0);
}
