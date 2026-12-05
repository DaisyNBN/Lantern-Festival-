#version 330 core
//GUIDE: https://learnopengl.com/Advanced-Lighting/HDR
//GUIDE:https://learnopengl.com/Advanced-Lighting/Bloom
in vec2 uv;
uniform sampler2D tex;       // float HDR color buffer (hdrBuffer in GUIDE)
uniform sampler2D bloomBlur;   // blurred bright (bloomBlur in GUIDE)
uniform bool hdr;            // tone mapping on/off
uniform bool bloom;
uniform float exposure;

out vec4 fragColor;

void main() {
    const float gamma = 2.2;
    vec3 hdrColor = texture(tex, uv).rgb;
    vec3 bloomColor = texture(bloomBlur, uv).rgb;

    if (bloom)
        hdrColor += bloomColor;          //additive blending

    if (hdr) {
        // exposure tone mapping
        //better than Reinhard because more suitable for dark night and bright laterns
        vec3 result = vec3(1.0) - exp(-hdrColor * exposure);
        // gamma correction
        result = pow(result, vec3(1.0 / gamma));
        fragColor = vec4(result, 1.0);
    } else {
        vec3 result = pow(hdrColor, vec3(1.0 / gamma));
        fragColor = vec4(result, 1.0);
    }
}
