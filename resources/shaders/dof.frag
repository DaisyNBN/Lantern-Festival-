#version 330 core
// Screen-space depth of field (gather / "scatter-as-gather" on a golden-angle spiral).
// Approach adapted from Dennis Gustafsson, "Bokeh depth of field in a single pass" (2018).
// Lantern Festival (Ke): runs on the HDR image (fog applied, bloom added here) before tone mapping,
// so out-of-focus lanterns turn into soft bokeh discs together with their glow.
in vec2 uv;
out vec4 fragColor;

uniform sampler2D colorTex;   // (fogged) HDR scene color
uniform sampler2D bloomTex;   // blurred bright parts
uniform bool addBloom;        // add bloomTex before blurring (bloom on)
uniform sampler2D depthTex;   // scene depth, in [0, 1]

uniform float nearPlane;
uniform float farPlane;
uniform vec2 texelSize;   // 1 / framebuffer size

uniform float focusDist;  // eye-space distance that is perfectly sharp
uniform float aperture; // how fast blur grows away from the focal plane (0 = pinhole)
uniform float maxBlur;  // largest blur radius, in pixels
uniform float sampleStep; // spiral spacing in pixels: smaller = more samples, smoother, slower
uniform bool showCoC;

const float GOLDEN_ANGLE = 2.39996323;
const int MAX_SAMPLES = 512;

float linearizeDepth(float d) {
    float zNdc = d * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane) /
           (farPlane + nearPlane - zNdc * (farPlane - nearPlane));
}

// HDR color at tc, with bloom added when it's on
vec3 hdrAt(vec2 tc) {
    vec3 c = texture(colorTex, tc).rgb;
    if (addBloom) c += texture(bloomTex, tc).rgb;
    return c;
}

// Circle-of-confusion radius in pixels for a point at eye depth z.
// Thin-lens shape: CoC ~ aperture * |z - focus| / z, so blur grows quickly in
// front of the focal plane and levels off toward infinity behind it.
float blurSize(float z) {
    float coc = aperture * abs(z - focusDist) / max(z, 1e-4);
    return clamp(coc, 0.0, 1.0) * maxBlur;
}

void main() {
    float centerDepth = linearizeDepth(texture(depthTex, uv).r);
    float centerSize = blurSize(centerDepth);
    vec3 centerColor = hdrAt(uv);

    if (showCoC) {
        // Red = in front of the focal plane, blue = behind it, brightness = blur radius.
        float s = maxBlur > 0.0 ? centerSize / maxBlur : 0.0;
        vec3 base = vec3(dot(centerColor, vec3(0.299, 0.587, 0.114))) * 0.25;
        vec3 tint = centerDepth < focusDist ? vec3(1.0, 0.15, 0.1) : vec3(0.1, 0.35, 1.0);
        fragColor = vec4(base + tint * s, 1.0);
        return;
    }

    vec3 color = centerColor;
    float total = 1.0;
    float radius = sampleStep;
    float angle = 0.0;
    for (int i = 0; i < MAX_SAMPLES && radius < maxBlur; i++) {
        vec2 tc = uv + vec2(cos(angle), sin(angle)) * texelSize * radius;
        vec3 sampleColor = hdrAt(tc);
        float sampleDepth = linearizeDepth(texture(depthTex, tc).r);
        float sampleSize = blurSize(sampleDepth);

        // A sample BEHIND the center pixel may not blur over it by more than the
        // center's own blur. This stops blurry backgrounds bleeding onto sharp
        // foreground edges, while blurry foregrounds still spill over sharp backgrounds.
        if (sampleDepth > centerDepth) {
            sampleSize = clamp(sampleSize, 0.0, centerSize * 2.0);
        }

        // Only count the sample if its own circle of confusion reaches this pixel.
        float m = smoothstep(radius - 0.5, radius + 0.5, sampleSize);
        color += mix(color / total, sampleColor, m);
        total += 1.0;

        radius += sampleStep / radius;   // spiral: samples stay evenly spread by area
        angle += GOLDEN_ANGLE;
    }

    fragColor = vec4(color / total, 1.0);
}
